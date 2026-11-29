#include "stm32h7xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
/* Peripheral initialization occurs in tasks, after scheduler start. */
HAL_StatusTypeDef HAL_InitTick(uint32_t priority) {(void)priority;return HAL_OK;}
uint32_t HAL_GetTick(void) {
    return __get_IPSR() ? xTaskGetTickCountFromISR() : xTaskGetTickCount();
}
void HAL_Delay(uint32_t ms) {vTaskDelay(pdMS_TO_TICKS(ms)+1);}
