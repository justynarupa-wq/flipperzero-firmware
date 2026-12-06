/* Read-only SDMMC1 + original FatFs, single task owns card. */
#include "stm32h7xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "ff.h"
#include "diskio.h"
#include "sd_range.h"
#include <string.h>
#include <stdbool.h>
static SD_HandleTypeDef sd;
static bool initialized;
static FATFS fs;
static uint32_t block[128] __attribute__((aligned(32)));
volatile uint32_t h743_sd_result;
volatile uint32_t h743_sd_entries;
void HAL_SD_MspInit(SD_HandleTypeDef* h) {
    if(h->Instance!=SDMMC1) return;
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_SDMMC1_CLK_ENABLE();
    GPIO_InitTypeDef gpio={.Mode=GPIO_MODE_AF_PP,.Pull=GPIO_PULLUP,
        .Speed=GPIO_SPEED_FREQ_VERY_HIGH,.Alternate=GPIO_AF12_SDMMC1};
    gpio.Pin=GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12;
    HAL_GPIO_Init(GPIOC,&gpio);
    gpio.Pin=GPIO_PIN_2; HAL_GPIO_Init(GPIOD,&gpio);
}
DSTATUS disk_status(BYTE d) {return d || !initialized ? STA_NOINIT : 0;}
DSTATUS disk_initialize(BYTE d) {
    if(d) return STA_NOINIT;
    if(initialized) return 0;
    sd.Instance=SDMMC1;
    sd.Init.ClockEdge=SDMMC_CLOCK_EDGE_RISING;
    sd.Init.ClockPowerSave=SDMMC_CLOCK_POWER_SAVE_DISABLE;
    sd.Init.BusWide=SDMMC_BUS_WIDE_1B;
    sd.Init.HardwareFlowControl=SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
    /* PLL2: HSI 64 MHz / 8 * 50 / 8 = 50 MHz (SDMMC source PLL2R).
     * Configure before HAL_SD_Init; only this task owns PLL2. */
    RCC_PeriphCLKInitTypeDef clk={0};
    clk.PeriphClockSelection=RCC_PERIPHCLK_SDMMC;
    clk.SdmmcClockSelection=RCC_SDMMCCLKSOURCE_PLL2;
    clk.PLL2.PLL2M=8; clk.PLL2.PLL2N=50;
    clk.PLL2.PLL2P=8; clk.PLL2.PLL2Q=8; clk.PLL2.PLL2R=8;
    clk.PLL2.PLL2RGE=RCC_PLL2VCIRANGE_3;
    clk.PLL2.PLL2VCOSEL=RCC_PLL2VCOWIDE;
    clk.PLL2.PLL2FRACN=0;
    /* PLL source is shared by PLL1/2/3: explicitly select HSI only if all off. */
    if((RCC->PLLCKSELR&RCC_PLLCKSELR_PLLSRC)!=RCC_PLLSOURCE_HSI) {
        if(RCC->CR&(RCC_CR_PLL1ON|RCC_CR_PLL2ON|RCC_CR_PLL3ON)) return STA_NOINIT;
        __HAL_RCC_PLL_PLLSOURCE_CONFIG(RCC_PLLSOURCE_HSI);
    }
    if(HAL_RCCEx_PeriphCLKConfig(&clk)!=HAL_OK) return STA_NOINIT;
    sd.Init.ClockDiv=99;
    initialized=HAL_SD_Init(&sd)==HAL_OK;
    return disk_status(d);
}
DRESULT disk_read(BYTE d,BYTE* dst,DWORD sector,UINT count) {
    if(d || !dst || !count) return RES_PARERR;
    if(!initialized) return RES_NOTRDY;
    if(!h743_sd_range_is_valid(sector,count,sd.SdCard.LogBlockNbr)) return RES_PARERR;
    while(count--) {
        if(HAL_SD_ReadBlocks(&sd,(uint8_t*)block,sector++,1,500)!=HAL_OK) {
            initialized=false;return RES_ERROR;
        }
        memcpy(dst,block,512);dst+=512;
    }
    return RES_OK;
}
DRESULT disk_write(BYTE d,const BYTE* src,DWORD s,UINT n) {
    (void)d;(void)src;(void)s;(void)n;return RES_WRPRT;
}
DRESULT disk_ioctl(BYTE d,BYTE cmd,void* out) {
    if(d || !initialized) return RES_NOTRDY;
    if(cmd==CTRL_SYNC) return RES_OK;
    if(!out) return RES_PARERR;
    if(cmd==GET_SECTOR_COUNT) *(DWORD*)out=sd.SdCard.LogBlockNbr;
    else if(cmd==GET_SECTOR_SIZE) *(WORD*)out=512;
    else return RES_PARERR;
    return RES_OK;
}
static void probe(void* arg) {
    (void)arg;
    FRESULT r=f_mount(&fs,"0:",1);
    h743_sd_result=0x100U+r;
    if(r==FR_OK) {
        DIR dir; FILINFO info;
        r=f_opendir(&dir,"0:/");
        if(r==FR_OK) {
            while((r=f_readdir(&dir,&info))==FR_OK && info.fname[0]) {
                h743_sd_entries++;
                if(h743_sd_entries>=1000) break;
            }
            f_closedir(&dir);
        }
        h743_sd_result=r==FR_OK?0x53444F4BU:0x200U+r;
    }
    f_mount(NULL,"0:",0);
    vTaskDelete(NULL);
}
void h743_sd_probe_start(void) {configASSERT(xTaskCreate(probe,"SDProbe",1536,NULL,3,NULL)==pdPASS);}
