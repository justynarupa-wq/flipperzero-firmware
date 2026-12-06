#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "stm32h7xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "core/check.h"
#include "core/thread.h"
#include "core/memmgr_heap.h"
#include <furi_hal_memory.h>
#include <furi_hal_interrupt.h>

static uintptr_t memory_pool_current;
static volatile uint32_t interrupt_time_in_isr_total;

FURI_NORETURN void __furi_crash_implementation(void) {
    bringup_panic();
    __builtin_unreachable();
}

FURI_NORETURN void __furi_halt_implementation(void) {
    bringup_panic();
    __builtin_unreachable();
}

FURI_NORETURN void __wrap___assert_func(
    const char* file, int line, const char* function, const char* expression) {
    (void)file;
    (void)line;
    (void)function;
    (void)expression;
    __furi_crash_implementation();
}

int __real_vsnprintf(char* buffer, size_t size, const char* format, va_list args);
int __wrap_vsnprintf(char* buffer, size_t size, const char* format, va_list args) {
    return __real_vsnprintf(buffer, size, format, args);
}

int __wrap_printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    va_list sizing_args;
    va_copy(sizing_args, args);
    int output_size = __real_vsnprintf(NULL, 0U, format, sizing_args);
    va_end(sizing_args);
    if(output_size < 0) {
        va_end(args);
        return output_size;
    }

    char stack_buffer[128];
    char* buffer = stack_buffer;
    if((size_t)output_size >= sizeof(stack_buffer)) {
        buffer = malloc((size_t)output_size + 1U);
        if(!buffer) {
            va_end(args);
            return -1;
        }
    }

    int result = __real_vsnprintf(buffer, (size_t)output_size + 1U, format, args);
    va_end(args);
    if(result > 0) furi_thread_stdout_write(buffer, (size_t)result);
    if(buffer != stack_buffer) free(buffer);
    return result;
}

int __wrap_fflush(FILE* stream) {
    if(stream == stdout) furi_thread_stdout_flush();
    return 0;
}

int __wrap_getchar(void) {
    char character;
    if(furi_thread_stdin_read(&character, 1U, FuriWaitForever) == 0U) return EOF;
    return (unsigned char)character;
}

int __wrap_putchar(int value) {
    char character = (char)value;
    return furi_thread_stdout_write(&character, 1U) == 1U ? (unsigned char)character : EOF;
}

int __wrap_putc(int value, FILE* stream) {
    UNUSED(stream);
    return __wrap_putchar(value);
}

int __wrap_snprintf(char* buffer, size_t size, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int result = __real_vsnprintf(buffer, size, format, args);
    va_end(args);
    return result;
}

int __wrap_puts(const char* string) {
    size_t size = furi_thread_stdout_write(string, strlen(string));
    size += furi_thread_stdout_write("\n", 1U);
    return (int)size;
}

uint32_t furi_hal_interrupt_get_time_in_isr_total(void) {
    return interrupt_time_in_isr_total;
}

extern void h743_xPortSysTickHandler(void);
void SysTick_Handler(void) {
    const uint32_t start = DWT->CYCCNT;
    h743_xPortSysTickHandler();
    interrupt_time_in_isr_total += DWT->CYCCNT - start;
}

void furi_hal_memory_init(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if(memory_pool_current == 0) memory_pool_current = (uintptr_t)&__pool_start__;
    __DMB();
    if(primask == 0) __enable_irq();
}

void* furi_hal_memory_alloc(size_t size) {
    if(__get_IPSR() != 0) bringup_panic();
    if(memory_pool_current == 0 || size == 0 || size > SIZE_MAX - 31U) return NULL;

    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    const uintptr_t start = (memory_pool_current + 31U) & ~(uintptr_t)31U;
    const size_t aligned_size = (size + 31U) & ~(size_t)31U;
    const uintptr_t end = (uintptr_t)&__pool_end__;
    void* ptr = NULL;
    if(start <= end && aligned_size <= end - start) {
        memory_pool_current = start + aligned_size;
        ptr = (void*)start;
    }
    __DMB();
    if(primask == 0) __enable_irq();
    return ptr;
}

size_t furi_hal_memory_get_free(void) {
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    const uintptr_t current = (memory_pool_current + 31U) & ~(uintptr_t)31U;
    const uintptr_t end = (uintptr_t)&__pool_end__;
    const size_t size = memory_pool_current != 0 && current <= end ? end - current : 0;
    if(primask == 0) __enable_irq();
    return size;
}

size_t furi_hal_memory_max_pool_block(void) {
    return furi_hal_memory_get_free() & ~(size_t)31U;
}

void* malloc(size_t size) {
    return pvPortMalloc(size ? size : 1);
}

void free(void* ptr) {
    vPortFree(ptr);
}

void* calloc(size_t count, size_t size) {
    if(size && count > SIZE_MAX / size) return NULL;

    const size_t total_size = count * size;
    void* ptr = malloc(total_size);
    if(ptr) memset(ptr, 0, total_size);
    return ptr;
}

void* realloc(void* ptr, size_t size) {
    if(size == 0) {
        free(ptr);
        return NULL;
    }
    if(ptr == NULL) return malloc(size);

    const size_t old_size = memmgr_heap_get_allocated_block_size(ptr);
    void* new_ptr = malloc(size);
    if(new_ptr) {
        memcpy(new_ptr, ptr, old_size < size ? old_size : size);
        free(ptr);
    }
    return new_ptr;
}

char* strdup(const char* str) {
    furi_check(((uintptr_t)str >> 2) != 0);

    const size_t size = strlen(str) + 1;
    char* copy = malloc(size);
    if(copy) memcpy(copy, str, size);
    return copy;
}

size_t memmgr_get_free_heap(void) {
    return xPortGetFreeHeapSize();
}

size_t memmgr_get_total_heap(void) {
    return configTOTAL_HEAP_SIZE;
}

size_t memmgr_get_minimum_free_heap(void) {
    return xPortGetMinimumEverFreeHeapSize();
}

void* memmgr_alloc_from_pool(size_t size) {
    void* ptr = furi_hal_memory_alloc(size);
    return ptr ? ptr : malloc(size);
}

size_t memmgr_pool_get_free(void) {
    return furi_hal_memory_get_free();
}

size_t memmgr_pool_get_max_block(void) {
    return furi_hal_memory_max_pool_block();
}

void* aligned_malloc(size_t size, size_t alignment) {
    if(alignment < sizeof(void*) || (alignment & (alignment - 1))) return NULL;
    if(alignment > SIZE_MAX - sizeof(void*) ||
       size > SIZE_MAX - (alignment - 1) - sizeof(void*)) {
        return NULL;
    }

    void* base = malloc(size + alignment - 1 + sizeof(void*));
    if(base == NULL) return NULL;

    uintptr_t address = ((uintptr_t)base + sizeof(void*) + alignment - 1) &
                        ~(uintptr_t)(alignment - 1);
    ((void**)address)[-1] = base;
    return (void*)address;
}

void aligned_free(void* ptr) {
    if(ptr) free(((void**)ptr)[-1]);
}
