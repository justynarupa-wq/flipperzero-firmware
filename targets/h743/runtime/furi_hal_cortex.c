#include "stm32h7xx.h"
#include <furi_hal_cortex.h>
#include <stdint.h>
extern void bringup_panic(void);
void furi_hal_cortex_init_early(void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    /* Cortex-M7 DWT lock access register. */
    *(volatile uint32_t*)0xE0001FB0UL=0xC5ACCE55UL;
    DWT->CYCCNT=0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    __DSB(); __ISB();
}
uint32_t furi_hal_cortex_instructions_per_microsecond(void) {return SystemCoreClock/1000000U;}
FuriHalCortexTimer furi_hal_cortex_timer_get(uint32_t us) {
    uint32_t rate=furi_hal_cortex_instructions_per_microsecond();
    if(!rate || us>UINT32_MAX/rate) bringup_panic();
    return (FuriHalCortexTimer){DWT->CYCCNT,rate*us};
}
bool furi_hal_cortex_timer_is_expired(FuriHalCortexTimer t) {return (uint32_t)(DWT->CYCCNT-t.start)>=t.value;}
void furi_hal_cortex_timer_wait(FuriHalCortexTimer t) {while(!furi_hal_cortex_timer_is_expired(t)) __NOP();}
void furi_hal_cortex_delay_us(uint32_t us) {furi_hal_cortex_timer_wait(furi_hal_cortex_timer_get(us));}
/* Watchpoint setup intentionally unavailable until debugger/MPU ownership is defined. */
void furi_hal_cortex_comp_enable(FuriHalCortexComp c,FuriHalCortexCompFunction f,uint32_t v,uint32_t m,FuriHalCortexCompSize s) {
    (void)c;(void)f;(void)v;(void)m;(void)s;bringup_panic();
}
void furi_hal_cortex_comp_reset(FuriHalCortexComp c) {(void)c;bringup_panic();}
