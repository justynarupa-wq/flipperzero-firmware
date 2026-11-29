/* Core-only RTC settings on H743 backup domain, no alarm/output on K1. */
#include "stm32h7xx.h"
#include <furi_hal_rtc.h>
#include <furi_hal_cortex.h>
extern void bringup_panic(void);
static bool ready;
static volatile uint32_t fallback[FuriHalRtcRegisterMAX];
#define RTC_MAGIC 0x48374301U
#define HEAP_SHIFT 8U
void furi_hal_rtc_init_early(void) {
    PWR->CR1 |= PWR_CR1_DBP;
    FuriHalCortexTimer t=furi_hal_cortex_timer_get(100000U);
    while(!(PWR->CR1&PWR_CR1_DBP)) if(furi_hal_cortex_timer_is_expired(t)) return;
    RCC->APB4ENR |= RCC_APB4ENR_RTCAPBEN;
    (void)RCC->APB4ENR;
    ready=true;
    if(RTC->BKP0R!=RTC_MAGIC) {
        for(unsigned i=1;i<FuriHalRtcRegisterMAX;i++) (&RTC->BKP0R)[i]=0;
        RTC->BKP0R=RTC_MAGIC;
    }
}
void furi_hal_rtc_init(void) {if(!ready) furi_hal_rtc_init_early();}
uint32_t furi_hal_rtc_get_register(FuriHalRtcRegister r) {
    if((unsigned)r>=FuriHalRtcRegisterMAX) bringup_panic();
    return ready?(&RTC->BKP0R)[r]:fallback[r];
}
void furi_hal_rtc_set_register(FuriHalRtcRegister r,uint32_t v) {
    if((unsigned)r>=FuriHalRtcRegisterMAX || r==FuriHalRtcRegisterHeader) bringup_panic();
    if(ready) (&RTC->BKP0R)[r]=v; else fallback[r]=v;
}
void furi_hal_rtc_set_heap_track_mode(FuriHalRtcHeapTrackMode mode) {
    if((unsigned)mode>FuriHalRtcHeapTrackModeAll) bringup_panic();
    uint32_t mask=__get_PRIMASK(); __disable_irq();
    uint32_t val=furi_hal_rtc_get_register(FuriHalRtcRegisterSystem);
    furi_hal_rtc_set_register(FuriHalRtcRegisterSystem,(val&~(3U<<HEAP_SHIFT))|((uint32_t)mode<<HEAP_SHIFT));
    __set_PRIMASK(mask);
}
FuriHalRtcHeapTrackMode furi_hal_rtc_get_heap_track_mode(void) {
    return (FuriHalRtcHeapTrackMode)((furi_hal_rtc_get_register(FuriHalRtcRegisterSystem)>>HEAP_SHIFT)&3U);
}
void furi_hal_rtc_set_fault_data(uint32_t v) {furi_hal_rtc_set_register(FuriHalRtcRegisterFaultData,v);}
uint32_t furi_hal_rtc_get_fault_data(void) {return furi_hal_rtc_get_register(FuriHalRtcRegisterFaultData);}
