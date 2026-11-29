#include "stm32h7xx.h"
#include <stdint.h>
#include <stdbool.h>

#define H743_ROM_BOOTLOADER 0x1FF09800UL
#define DFU_MAGIC 0x48374446UL
static volatile uint32_t boot_request[2] __attribute__((section(".noinit"), used));

__attribute__((naked, noreturn)) static void jump_to_rom(uint32_t stack, uint32_t entry) {
    (void)stack; (void)entry;
    __asm volatile("msr msp, r0\n cpsie i\n bx r1");
}

void h743_dfu_boot_if_requested(void) {
    const bool requested = (RCC->RSR & RCC_RSR_SFTRSTF) &&
                           boot_request[0] == DFU_MAGIC && boot_request[1] == ~DFU_MAGIC;
    boot_request[0] = 0; boot_request[1] = 0;
    if(!requested) return;
    const uint32_t* vectors = (const uint32_t*)H743_ROM_BOOTLOADER;
    __disable_irq();
    SCB->VTOR = H743_ROM_BOOTLOADER;
    __DSB(); __ISB();
    jump_to_rom(vectors[0], vectors[1]);
}

void h743_request_dfu(void) {
    boot_request[0] = DFU_MAGIC; boot_request[1] = ~DFU_MAGIC;
    __DSB();
    NVIC_SystemReset();
}
