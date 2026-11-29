#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "ff.h"
FRESULT h743_sd_list_open(const char* path, uint32_t max_size);
FRESULT h743_sd_list_next(char* name, unsigned capacity, uint32_t* size, bool* directory,
                          bool* present, bool* more);
void h743_sd_list_close(void);
/* Open an entry for hashing without unmounting its parent directory. */
FRESULT h743_sd_list_file_open(const char* name);
