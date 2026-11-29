#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef bool (*H743SectorRead)(uint32_t lba, uint8_t* sector, void* context);
/* Returns a Microsoft Basic Data partition only after validating GPT CRCs and bounds. */
bool h743_gpt_partition(H743SectorRead read_sector, void* context, uint32_t sectors,
                        uint32_t* start, uint32_t* length);
