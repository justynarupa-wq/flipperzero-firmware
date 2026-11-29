#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "FreeRTOS.h"
/* Single task owns read/write/reconfiguration; ISR owns RX producer. */
void h743_serial_init(void);
void h743_serial_baud(uint32_t baud);
size_t h743_serial_read(uint8_t *dst,size_t n,TickType_t deadline);
size_t h743_serial_write(const uint8_t *src,size_t n,TickType_t deadline);
bool h743_serial_drain(TickType_t deadline);
