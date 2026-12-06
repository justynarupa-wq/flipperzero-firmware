#pragma once
#include <stdint.h>
/* Accounts FreeRTOS SysTick only; external IRQ dispatch is not implemented. */
uint32_t furi_hal_interrupt_get_time_in_isr_total(void);
