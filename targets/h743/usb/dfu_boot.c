#include "stm32h7xx.h"
#include <stdint.h>
#include <stdbool.h>

#define H743_ROM_BOOTLOADER 0x1FF09800UL
#define DFU_MAGIC 0x48374446UL
/* BKP30/31 are reserved for this one-shot request, outside Furi's RTC slots. */
static bool backup_access(void) {
    RCC->APB4ENR |= RCC_APB4ENR_RTCAPBEN;
    (void)RCC->APB4ENR;
    PWR->CR1 |= PWR_CR1_DBP;
    for(uint32_t count=0; count<1000000U; ++count)
        if(PWR->CR1 & PWR_CR1_DBP) return true;
    return false;
}

__attribute__((naked, noreturn)) static void jump_to_rom(uint32_t stack, uint32_t entry) {
    (void)stack; (void)entry;
    __asm volatile("msr msp, r0\n cpsie i\n bx r1");
}

void h743_dfu_boot_if_requested(void) {
    if(!backup_access()) return;
    const bool marker = RTC->BKP30R == DFU_MAGIC && RTC->BKP31R == ~DFU_MAGIC;
    if(!marker) return;
    RTC->BKP30R = 0; RTC->BKP31R = 0;
    if(!(RCC->RSR & RCC_RSR_SFTRSTF)) return;
    const uint32_t* vectors = (const uint32_t*)H743_ROM_BOOTLOADER;
    __disable_irq();
    SCB->VTOR = H743_ROM_BOOTLOADER;
    __DSB(); __ISB();
    jump_to_rom(vectors[0], vectors[1]);
}

void h743_request_dfu(void) {
    if(!backup_access()) return;
    RTC->BKP30R = DFU_MAGIC; RTC->BKP31R = ~DFU_MAGIC;
    if(RTC->BKP30R != DFU_MAGIC || RTC->BKP31R != ~DFU_MAGIC) return;
    __DSB();
    NVIC_SystemReset();
}
