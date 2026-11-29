/* Alternative to lib/u8g2/u8g2_glue.c for the H743 target only.
 * Retains upstream Canvas API and native vertical-LSB 128x64 buffer.
 * Do not link both glue implementations.
 */
#include "u8g2_glue.h"
static const u8x8_display_info_t display = {
    .tile_width=16, .tile_height=8, .pixel_width=128, .pixel_height=64,
};
static uint8_t virtual_display(u8x8_t* u8x8,uint8_t msg,uint8_t arg,void* ptr) {
    (void)arg; (void)ptr;
    switch(msg) {
    case U8X8_MSG_DISPLAY_SETUP_MEMORY:
        u8x8_d_helper_display_setup_memory(u8x8,&display); return 1;
    case U8X8_MSG_DISPLAY_INIT:
    case U8X8_MSG_DISPLAY_DRAW_TILE:
    case U8X8_MSG_DISPLAY_SET_POWER_SAVE:
    case U8X8_MSG_DISPLAY_SET_FLIP_MODE:
        return 1;
    default: return 0;
    }
}
uint8_t u8g2_gpio_and_delay_stm32(u8x8_t* u,uint8_t m,uint8_t a,void* p) {
    (void)u;(void)m;(void)a;(void)p;return 1;
}
uint8_t u8x8_hw_spi_stm32(u8x8_t* u,uint8_t m,uint8_t a,void* p) {
    (void)u;(void)m;(void)a;(void)p;return 1;
}
void u8g2_Setup_st756x_flipper(u8g2_t* u,const u8g2_cb_t* rotation,
    u8x8_msg_cb byte_cb,u8x8_msg_cb gpio_cb) {
    uint8_t height;
    u8g2_SetupDisplay(u,virtual_display,u8x8_cad_001,byte_cb,gpio_cb);
    uint8_t* buf=u8g2_m_16_8_f(&height);
    u8g2_SetupBuffer(u,buf,height,u8g2_ll_hvline_vertical_top_lsb,rotation);
}
void u8x8_d_st756x_init(u8x8_t* u,uint8_t c,uint8_t r,bool b) {
    (void)u;(void)c;(void)r;(void)b;
}
void u8x8_d_st756x_set_contrast(u8x8_t* u,int8_t c) {(void)u;(void)c;}
