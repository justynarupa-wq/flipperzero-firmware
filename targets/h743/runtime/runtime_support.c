#include <stdlib.h>
#include <string.h>
#include "stm32h7xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "core/check.h"
#include "core/memmgr_heap.h"
#include <furi_hal_memory.h>
#include <furi_hal_interrupt.h>
extern void bringup_panic(void);
FURI_NORETURN void __furi_crash_implementation(void) {bringup_panic();__builtin_unreachable();}
FURI_NORETURN void __furi_halt_implementation(void) {bringup_panic();__builtin_unreachable();}
uint32_t furi_hal_interrupt_get_time_in_isr_total(void) {return 0;}
/* No permanent pool until loader and memory partitioning are implemented. */
void furi_hal_memory_init(void) {}
void* furi_hal_memory_alloc(size_t n) {(void)n;return NULL;}
size_t furi_hal_memory_get_free(void) {return 0;}
size_t furi_hal_memory_max_pool_block(void) {return 0;}
extern size_t h743_heap_payload_size(const void* ptr);
void* malloc(size_t n) {return pvPortMalloc(n?n:1);}
void free(void* p) {vPortFree(p);}
void* calloc(size_t n,size_t size) {
    if(size && n>SIZE_MAX/size) return NULL;
    return malloc(n*size);
}
void* realloc(void* p,size_t n) {
    if(!n) {free(p);return NULL;}
    if(!p) return malloc(n);
    size_t old=h743_heap_payload_size(p);
    void* out=malloc(n);
    if(out) {memcpy(out,p,old<n?old:n);free(p);}
    return out;
}
char* strdup(const char* s) {size_t n=strlen(s)+1;char* p=malloc(n);memcpy(p,s,n);return p;}
size_t memmgr_get_free_heap(void) {return xPortGetFreeHeapSize();}
size_t memmgr_get_total_heap(void) {return configTOTAL_HEAP_SIZE;}
size_t memmgr_get_minimum_free_heap(void) {return xPortGetMinimumEverFreeHeapSize();}
void* memmgr_alloc_from_pool(size_t n) {return malloc(n);}
size_t memmgr_pool_get_free(void) {return 0;}
size_t memmgr_pool_get_max_block(void) {return 0;}
void* aligned_malloc(size_t n,size_t a) {
    if(a<sizeof(void*) || (a&(a-1)) || n>SIZE_MAX-a-sizeof(void*)) return NULL;
    void* base=malloc(n+a-1+sizeof(void*));
    uintptr_t addr=((uintptr_t)base+sizeof(void*)+a-1)&~(uintptr_t)(a-1);
    ((void**)addr)[-1]=base;return (void*)addr;
}
void aligned_free(void* p) {if(p) free(((void**)p)[-1]);}
