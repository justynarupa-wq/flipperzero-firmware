#include "u8g2_glue.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include <string.h>
static u8g2_t display;
volatile uint32_t h743_gui_result;
uint8_t h743_gui_frame[1024];
static void gui_probe(void* arg) {
    (void)arg;
    u8g2_Setup_st756x_flipper(&display,U8G2_R0,u8x8_hw_spi_stm32,u8g2_gpio_and_delay_stm32);
    u8g2_InitDisplay(&display);
    u8g2_ClearBuffer(&display);
    u8g2_DrawPixel(&display,0,0);
    u8g2_DrawPixel(&display,127,63);
    uint8_t* buf=u8g2_GetBufferPtr(&display);
    configASSERT(buf[0]==1 && buf[1023]==128);
    memcpy(h743_gui_frame,buf,sizeof(h743_gui_frame));
    u8g2_SendBuffer(&display);
    h743_gui_result=0x4755494FU;
    vTaskDelete(NULL);
}
void h743_gui_probe_start(void) {configASSERT(xTaskCreate(gui_probe,"GUIProbe",1024,NULL,3,NULL)==pdPASS);}
