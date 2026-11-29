/* Read-only SDMMC1 + original FatFs, single task owns card. */
#include "stm32h7xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "ff.h"
#include "diskio.h"
#include <string.h>
#include <stdbool.h>
#include "gpt.h"
#include "storage_path.h"
#include "sd_read.h"
#include "sd_list.h"
static SD_HandleTypeDef sd;
static bool initialized;
static FATFS fs;
static FIL read_file;
static bool read_open;
static DIR list_dir;
static FILINFO list_pending;
static bool list_open, list_has;
static char list_path[256];
static uint32_t list_max_size;
static uint32_t block[128] __attribute__((aligned(32)));
static uint32_t volume_start, volume_sectors;
static bool raw_read(uint32_t sector, uint8_t* dst, void* context) {
    (void)context;
    if(HAL_SD_ReadBlocks(&sd,(uint8_t*)block,sector,1,500)!=HAL_OK) return false;
    memcpy(dst,block,512);
    return true;
}
volatile uint32_t h743_sd_result;
volatile uint32_t h743_sd_entries;
volatile uint32_t h743_sd_stage, h743_sd_hal_error;
volatile uint32_t h743_sd_boot_signature, h743_sd_partition_type, h743_sd_partition_lba;
static void inspect_boot_sector(void);
/* Single-owner, read-only metadata lookup limited to /ext. */
FRESULT h743_sd_stat(const char* path, uint32_t* size, bool* directory) {
    if(read_open || list_open) return FR_LOCKED;
    char name[256];
    if(!h743_storage_path(path,name,sizeof(name))) return FR_INVALID_NAME;
    const char* suffix=name+2;
    FRESULT result=f_mount(&fs,"0:",1);
    if(result==FR_OK) {
        if(!*suffix || strcmp(suffix,"/")==0) {*size=0;*directory=true;}
        else {
            FILINFO info;
            result=f_stat(name,&info);
            if(result==FR_OK) {
                if((uint64_t)info.fsize>UINT32_MAX) result=FR_INVALID_PARAMETER;
                else {*size=(uint32_t)info.fsize;*directory=(info.fattrib & AM_DIR)!=0;}
            }
        }
    }
    f_mount(NULL,"0:",0);
    return result;
}
/* Streaming file API. The RPC transport must close it on disconnect. */
void h743_sd_read_close(void) {
    if(!read_open) return;
    f_close(&read_file);
    read_open=false;
    if(!list_open) f_mount(NULL,"0:",0);
}
FRESULT h743_sd_read_open(const char* path) {
    char name[256];
    if(read_open || list_open) return FR_LOCKED;
    if(!h743_storage_path(path,name,sizeof(name)) || !name[2] || strcmp(name+2,"/")==0)
        return FR_INVALID_NAME;
    FRESULT result=f_mount(&fs,"0:",1);
    if(result==FR_OK) result=f_open(&read_file,name,FA_READ);
    if(result==FR_OK) read_open=true;
    else f_mount(NULL,"0:",0);
    return result;
}
FRESULT h743_sd_read_next(void* buffer, unsigned capacity, unsigned* bytes, bool* more) {
    if(!read_open || !buffer || !bytes || !more || !capacity) return FR_INVALID_PARAMETER;
    UINT received=0;
    FRESULT result=f_read(&read_file,buffer,capacity,&received);
    *bytes=received;
    *more=result==FR_OK && f_tell(&read_file)<f_size(&read_file);
    if(result!=FR_OK || !*more) h743_sd_read_close();
    return result;
}
void h743_sd_list_close(void) {
    if(!list_open) return;
    h743_sd_read_close();
    f_closedir(&list_dir); list_open=false; list_has=false;
    f_mount(NULL,"0:",0);
}
static FRESULT list_advance(void) {
    FRESULT result;
    for(;;) {
        result=f_readdir(&list_dir,&list_pending);
        if(result!=FR_OK || !list_pending.fname[0]) {list_has=false;return result;}
        bool ascii=true;
        for(const unsigned char* p=(const unsigned char*)list_pending.fname;*p;p++)
            if(*p>=0x80) {ascii=false;break;}
        if(ascii && (!list_max_size || list_pending.fsize<=list_max_size) &&
           (uint64_t)list_pending.fsize<=UINT32_MAX) {list_has=true;return FR_OK;}
    }
}
FRESULT h743_sd_list_open(const char* path,uint32_t max_size) {
    char name[256];
    if(read_open || list_open) return FR_LOCKED;
    if(!h743_storage_path(path,name,sizeof(name))) return FR_INVALID_NAME;
    if(!name[2]) {name[2]='/';name[3]='\0';}
    FRESULT result=f_mount(&fs,"0:",1);
    if(result==FR_OK) result=f_opendir(&list_dir,name);
    if(result==FR_OK) {
        list_open=true;list_max_size=max_size;strcpy(list_path,name);
        result=list_advance();
        if(result!=FR_OK) h743_sd_list_close();
    } else f_mount(NULL,"0:",0);
    return result;
}
FRESULT h743_sd_list_next(char* name,unsigned capacity,uint32_t* size,bool* directory,
                          bool* present,bool* more) {
    if(!list_open || !name || !size || !directory || !present || !more) return FR_INVALID_PARAMETER;
    *present=list_has;
    if(!list_has) {*more=false;return FR_OK;}
    size_t len=strlen(list_pending.fname);
    if(len+1>capacity) {h743_sd_list_close();return FR_INVALID_NAME;}
    memcpy(name,list_pending.fname,len+1);
    *size=(uint32_t)list_pending.fsize;*directory=(list_pending.fattrib&AM_DIR)!=0;
    FRESULT result=list_advance();
    *more=result==FR_OK && list_has;
    if(result!=FR_OK) h743_sd_list_close();
    return result;
}
FRESULT h743_sd_list_file_open(const char* name) {
    if(!list_open || read_open || !name || strchr(name,'/') || strchr(name,'\\')) return FR_INVALID_PARAMETER;
    char path[512];size_t prefix=strlen(list_path), length=strlen(name);
    bool slash=prefix && list_path[prefix-1]!='/';
    if(prefix+slash+length+1>sizeof(path)) return FR_INVALID_NAME;
    memcpy(path,list_path,prefix);
    if(slash) path[prefix++]='/';
    memcpy(path+prefix,name,length+1);
    FRESULT result=f_open(&read_file,path,FA_READ);
    if(result==FR_OK) read_open=true;
    return result;
}
/* Called only by the RPC task; the standalone probe is disabled in RPC builds. */
bool h743_sd_space(uint64_t* total, uint64_t* free_space) {
    if(read_open || list_open) return false;
    FATFS* mounted = NULL;
    DWORD free_clusters = 0;
    FRESULT result = f_mount(&fs, "0:", 1);
    h743_sd_result = 0x100U + result;
    if(result == FR_OK) result = f_getfree("0:", &free_clusters, &mounted);
    if(result != FR_OK && h743_sd_result == 0x100U) h743_sd_result = 0x200U + result;
    if(result != FR_OK && initialized) inspect_boot_sector();
    if(result == FR_OK) {
        *total = (uint64_t)(mounted->n_fatent - 2U) * mounted->csize * 512U;
        *free_space = (uint64_t)free_clusters * mounted->csize * 512U;
    }
    f_mount(NULL, "0:", 0);
    return result == FR_OK;
}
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
DSTATUS disk_status(BYTE d) {return d || !initialized ? STA_NOINIT : STA_PROTECT;}
DSTATUS disk_initialize(BYTE d) {
    if(d) return STA_NOINIT;
    if(initialized) return disk_status(d);
    h743_sd_stage=1; h743_sd_hal_error=0;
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
        if(RCC->CR&(RCC_CR_PLL1ON|RCC_CR_PLL2ON|RCC_CR_PLL3ON)) {h743_sd_stage=2;return STA_NOINIT;}
        __HAL_RCC_PLL_PLLSOURCE_CONFIG(RCC_PLLSOURCE_HSI);
    }
    if(HAL_RCCEx_PeriphCLKConfig(&clk)!=HAL_OK) {h743_sd_stage=3;return STA_NOINIT;}
    sd.Init.ClockDiv=4;
    initialized=HAL_SD_Init(&sd)==HAL_OK;
    h743_sd_stage=initialized?5:4; h743_sd_hal_error=HAL_SD_GetError(&sd);
    if(initialized) {
        uint8_t sector[512];
        volume_start=0; volume_sectors=sd.SdCard.LogBlockNbr;
        if(!raw_read(0,sector,NULL)) {initialized=false;h743_sd_stage=6;return STA_NOINIT;}
        bool protective=false;
        if(sector[510]==0x55 && sector[511]==0xaa)
            for(unsigned i=0;i<4;i++) if(sector[446+i*16+4]==0xee) protective=true;
        if(protective && !h743_gpt_partition(raw_read,NULL,sd.SdCard.LogBlockNbr,
                                             &volume_start,&volume_sectors)) {
            initialized=false; h743_sd_stage=7; return STA_NOINIT;
        }
    }
    return disk_status(d);
}
DRESULT disk_read(BYTE d,BYTE* dst,DWORD sector,UINT count) {
    if(d || !dst || !count) return RES_PARERR;
    if(!initialized) return RES_NOTRDY;
    if((uint64_t)sector+count>volume_sectors) return RES_PARERR;
    while(count--) {
        if(!raw_read(volume_start+sector++,dst,NULL)) {
            initialized=false;return RES_ERROR;
        }
        dst+=512;
    }
    return RES_OK;
}
static void inspect_boot_sector(void) {
    uint8_t sector[512];
    h743_sd_boot_signature=h743_sd_partition_type=h743_sd_partition_lba=0;
    if(!raw_read(0,sector,NULL)) return;
    h743_sd_boot_signature=(uint32_t)sector[510] | ((uint32_t)sector[511]<<8);
    h743_sd_partition_type=sector[450];
    h743_sd_partition_lba=(uint32_t)sector[454] | ((uint32_t)sector[455]<<8) |
        ((uint32_t)sector[456]<<16) | ((uint32_t)sector[457]<<24);
}
DRESULT disk_write(BYTE d,const BYTE* src,DWORD s,UINT n) {
    (void)d;(void)src;(void)s;(void)n;return RES_WRPRT;
}
DRESULT disk_ioctl(BYTE d,BYTE cmd,void* out) {
    if(d || !initialized) return RES_NOTRDY;
    if(cmd==CTRL_SYNC) return RES_OK;
    if(!out) return RES_PARERR;
    if(cmd==GET_SECTOR_COUNT) *(DWORD*)out=volume_sectors;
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
