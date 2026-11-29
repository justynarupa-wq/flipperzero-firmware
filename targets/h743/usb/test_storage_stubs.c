#include <stdbool.h>
#include <stdint.h>
#include "ff.h"
volatile uint32_t h743_sd_result, h743_sd_stage, h743_sd_hal_error;
volatile uint32_t h743_sd_boot_signature, h743_sd_partition_type, h743_sd_partition_lba;
bool h743_sd_space(uint64_t* total,uint64_t* free_space) {(void)total;(void)free_space;return false;}
FRESULT h743_sd_stat(const char* path,uint32_t* size,bool* directory) {
    (void)path;(void)size;(void)directory;return FR_NOT_READY;
}
