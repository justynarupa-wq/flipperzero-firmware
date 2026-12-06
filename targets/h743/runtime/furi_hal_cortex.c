#include "stm32h7xx.h"
#include <furi_hal_cortex.h>
#include <stdint.h>
extern void bringup_panic(void);

#undef COMP0
#undef COMP1
#undef COMP2
#undef COMP3

void furi_hal_cortex_init_early(void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk | CoreDebug_DEMCR_MON_EN_Msk;
    SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk | SCB_SHCSR_BUSFAULTENA_Msk |
                  SCB_SHCSR_USGFAULTENA_Msk;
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
void furi_hal_cortex_comp_enable(
    FuriHalCortexComp comp,
    FuriHalCortexCompFunction function,
    uint32_t value,
    uint32_t mask,
    FuriHalCortexCompSize size) {
    const uint32_t function_reg = (uint32_t)function | ((uint32_t)size << 10);

    switch(comp) {
    case FuriHalCortexComp0:
        DWT->COMP0 = value;
        DWT->MASK0 = mask;
        DWT->FUNCTION0 = function_reg;
        break;
    case FuriHalCortexComp1:
        DWT->COMP1 = value;
        DWT->MASK1 = mask;
        DWT->FUNCTION1 = function_reg;
        break;
    case FuriHalCortexComp2:
        DWT->COMP2 = value;
        DWT->MASK2 = mask;
        DWT->FUNCTION2 = function_reg;
        break;
    case FuriHalCortexComp3:
        DWT->COMP3 = value;
        DWT->MASK3 = mask;
        DWT->FUNCTION3 = function_reg;
        break;
    default:
        bringup_panic();
    }
}

void furi_hal_cortex_comp_reset(FuriHalCortexComp comp) {
    switch(comp) {
    case FuriHalCortexComp0:
        DWT->COMP0 = 0;
        DWT->MASK0 = 0;
        DWT->FUNCTION0 = 0;
        break;
    case FuriHalCortexComp1:
        DWT->COMP1 = 0;
        DWT->MASK1 = 0;
        DWT->FUNCTION1 = 0;
        break;
    case FuriHalCortexComp2:
        DWT->COMP2 = 0;
        DWT->MASK2 = 0;
        DWT->FUNCTION2 = 0;
        break;
    case FuriHalCortexComp3:
        DWT->COMP3 = 0;
        DWT->MASK3 = 0;
        DWT->FUNCTION3 = 0;
        break;
    default:
        bringup_panic();
    }
}
