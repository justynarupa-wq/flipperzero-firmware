#pragma once
#include <stdbool.h>
#include "ff.h"
/* One reader at a time; close on disconnect. No write operations. */
FRESULT h743_sd_read_open(const char* path);
FRESULT h743_sd_read_next(void* buffer, unsigned capacity, unsigned* bytes, bool* more);
void h743_sd_read_close(void);
