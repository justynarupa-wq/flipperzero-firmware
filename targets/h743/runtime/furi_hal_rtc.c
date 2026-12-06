/* Core-only RTC settings on H743 backup domain, no alarm/output on K1. */
#include "stm32h7xx.h"
#include <furi_hal_rtc.h>
#include <furi_hal_cortex.h>
extern void bringup_panic(void);
static bool ready;
static bool calendar_ready;
static volatile uint32_t fallback[FuriHalRtcRegisterMAX];
#define RTC_MAGIC 0x48374301U
#define H743_RTC_INIT_MASK 0xFFFFFFFFU
#define HEAP_SHIFT 20U
volatile uint32_t h743_rtc_apb4enr_result;

static void rtc_enable_access(void) {
    PWR->CR1 |= PWR_CR1_DBP;
    RCC->APB4ENR |= RCC_APB4ENR_RTCAPBEN;
    h743_rtc_apb4enr_result = RCC->APB4ENR;
}

void furi_hal_rtc_init_early(void) {
    PWR->CR1 |= PWR_CR1_DBP;
    FuriHalCortexTimer t=furi_hal_cortex_timer_get(100000U);
    while(!(PWR->CR1&PWR_CR1_DBP)) if(furi_hal_cortex_timer_is_expired(t)) return;
    rtc_enable_access();
    ready=true;
    /* Preserve an existing backup clock source; never reset the backup domain. */
    if((RCC->BDCR & RCC_BDCR_RTCSEL) == 0) {
        RCC->BDCR |= RCC_BDCR_LSEON;
        t=furi_hal_cortex_timer_get(2000000U);
        while(!(RCC->BDCR & RCC_BDCR_LSERDY)) {
            if(furi_hal_cortex_timer_is_expired(t)) break;
        }
        if(RCC->BDCR & RCC_BDCR_LSERDY) RCC->BDCR |= RCC_BDCR_RTCSEL_0;
    }
    if((RCC->BDCR & RCC_BDCR_RTCSEL)==RCC_BDCR_RTCSEL_0 &&
       (RCC->BDCR & RCC_BDCR_LSERDY)) {
        RCC->BDCR |= RCC_BDCR_RTCEN;
        calendar_ready=true;
    }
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

/* RTC calendar, UTC, LSE 32768 Hz. Alarm IRQ is not yet implemented. */
static bool wait_isr(uint32_t bit) {
    FuriHalCortexTimer timer=furi_hal_cortex_timer_get(100000U);
    while(!(RTC->ISR&bit)) if(furi_hal_cortex_timer_is_expired(timer)) return false;
    return true;
}
static uint32_t bcd(uint32_t x) {return ((x/10U)<<4)|(x%10U);}
static uint32_t unbcd(uint32_t x) {return (x>>4)*10U+(x&15U);}
bool h743_rtc_calendar_available(void) {return calendar_ready;}
bool h743_rtc_datetime_valid(void) {
    if(!calendar_ready) return false;
    rtc_enable_access();
    uint32_t mask=__get_PRIMASK(); __disable_irq();
    uint32_t time=RTC->TR,date=RTC->DR;
    __set_PRIMASK(mask);
    DateTime datetime={.hour=unbcd((time>>16)&0x3F),.minute=unbcd((time>>8)&0x7F),
        .second=unbcd(time&0x7F),.year=2000+unbcd((date>>16)&0xFF),
        .month=unbcd((date>>8)&0x1F),.day=unbcd(date&0x3F),.weekday=(date>>13)&7U};
    return datetime_validate_datetime(&datetime);
}
volatile uint32_t h743_rtc_set_result;

bool h743_rtc_set_datetime_checked(DateTime* dt) {
    h743_rtc_set_result = 0x52544301U;
    if(!calendar_ready || !dt || !datetime_validate_datetime(dt) ||
       dt->day > datetime_get_days_per_month(datetime_is_leap_year(dt->year), dt->month)) {
        h743_rtc_set_result = 0x52544302U;
        return false;
    }

    rtc_enable_access();
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;
    RTC->ISR = H743_RTC_INIT_MASK;
    if(!wait_isr(RTC_ISR_INITF)) {
        RTC->ISR &= ~RTC_ISR_INIT;
        RTC->WPR = 0xFF;
        __set_PRIMASK(mask);
        h743_rtc_set_result = 0x52544303U;
        return false;
    }

    RTC->CR &= ~(RTC_CR_FMT | RTC_CR_BYPSHAD);
    RTC->PRER = (127U << 16) | 255U;
    RTC->TR = (bcd(dt->hour) << 16) | (bcd(dt->minute) << 8) | bcd(dt->second);
    RTC->DR = (bcd(dt->year - 2000U) << 16) | ((uint32_t)dt->weekday << 13) |
              (bcd(dt->month) << 8) | bcd(dt->day);
    RTC->ISR &= ~RTC_ISR_INIT;
    RTC->WPR = 0xFF;
    furi_hal_rtc_sync_shadow();
    __set_PRIMASK(mask);

    if(!h743_rtc_datetime_valid()) {
        h743_rtc_set_result = 0x52544304U;
        return false;
    }
    h743_rtc_set_result = 0x52544305U;
    return true;
}

void furi_hal_rtc_sync_shadow(void) {
    if(!calendar_ready) return;
    rtc_enable_access();
    if(!(RTC->CR&RTC_CR_BYPSHAD)) {
        RTC->WPR=0xCA; RTC->WPR=0x53;
        RTC->ISR &= ~RTC_ISR_RSF;
        RTC->WPR=0xFF;
        if(!wait_isr(RTC_ISR_RSF)) calendar_ready=false;
    }
}
void furi_hal_rtc_set_datetime(DateTime* dt) {
    if(!h743_rtc_set_datetime_checked(dt)) bringup_panic();
}
void furi_hal_rtc_get_datetime(DateTime* dt) {
    if(!dt || !calendar_ready) bringup_panic();
    rtc_enable_access();
    uint32_t mask=__get_PRIMASK(); __disable_irq();
    uint32_t time=RTC->TR,date=RTC->DR;
    __set_PRIMASK(mask);
    *dt=(DateTime){.hour=unbcd((time>>16)&0x3F),.minute=unbcd((time>>8)&0x7F),
        .second=unbcd(time&0x7F),.year=2000+unbcd((date>>16)&0xFF),
        .month=unbcd((date>>8)&0x1F),.day=unbcd(date&0x3F),.weekday=(date>>13)&7U};
    if(!datetime_validate_datetime(dt)) bringup_panic();
}
uint32_t furi_hal_rtc_get_timestamp(void) {
    DateTime dt; furi_hal_rtc_get_datetime(&dt); return datetime_datetime_to_timestamp(&dt);
}
static void system_field(uint32_t mask,uint32_t value) {
    uint32_t irq=__get_PRIMASK(); __disable_irq();
    uint32_t old=furi_hal_rtc_get_register(FuriHalRtcRegisterSystem);
    furi_hal_rtc_set_register(FuriHalRtcRegisterSystem,(old&~mask)|(value&mask));
    __set_PRIMASK(irq);
}
void furi_hal_rtc_set_flag(FuriHalRtcFlag f) {system_field((uint32_t)f<<8,(uint32_t)f<<8);}
void furi_hal_rtc_reset_flag(FuriHalRtcFlag f) {system_field((uint32_t)f<<8,0);}
bool furi_hal_rtc_is_flag_set(FuriHalRtcFlag f) {return (furi_hal_rtc_get_register(FuriHalRtcRegisterSystem)&((uint32_t)f<<8))!=0;}
void furi_hal_rtc_set_log_level(uint8_t l) {system_field(15U,l);}
uint8_t furi_hal_rtc_get_log_level(void) {return furi_hal_rtc_get_register(FuriHalRtcRegisterSystem)&15U;}
void furi_hal_rtc_set_boot_mode(FuriHalRtcBootMode mode) {if(mode!=FuriHalRtcBootModeNormal) bringup_panic();system_field(15U<<16,0);}
FuriHalRtcBootMode furi_hal_rtc_get_boot_mode(void) {return FuriHalRtcBootModeNormal;}
