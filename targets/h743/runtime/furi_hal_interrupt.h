#pragma once
#include <stdint.h>
/* ISR accounting unavailable during bring-up. */
uint32_t furi_hal_interrupt_get_time_in_isr_total(void);
