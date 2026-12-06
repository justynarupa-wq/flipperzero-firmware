/* Development CDC maintenance endpoint; no RPC or official Flipper identity. */
#include "stm32h7xx_hal.h"
#include "usbd_core.h"
#include "usbd_cdc.h"
#include "FreeRTOS.h"
#include "stream_buffer.h"
#include "task.h"
#include "dfu_command.h"
#include "rom_dfu.h"
#include "h743_usb_log.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#ifndef H743_USB_VID
#error Set an authorized USB VID/PID for your device
#endif
/* CDC class is single-instance. Middleware allocates from USB ISR. */
static USBD_CDC_HandleTypeDef class_storage;
static bool class_allocated;
void* h743_usbd_alloc(size_t n) {
    if(class_allocated || n>sizeof(class_storage)) return NULL;
    class_allocated=true;memset(&class_storage,0,sizeof(class_storage));return &class_storage;
}
void h743_usbd_free(void* p) {if(p==&class_storage) class_allocated=false;}
static USBD_HandleTypeDef usb;
static PCD_HandleTypeDef pcd;
static uint8_t rx[64],tx[64];
static volatile bool pending,configured;
static volatile bool terminal_open;
static volatile uint32_t generation;
static volatile uint16_t length;
static StreamBufferHandle_t log_stream;
volatile uint32_t h743_usb_result;
static uint8_t line[7]={0x00,0xC2,0x01,0,0,0,8};
static uint8_t device_desc[]={18,1,0,2,2,0,0,64,H743_USB_VID&255,H743_USB_VID>>8,H743_USB_PID&255,H743_USB_PID>>8,0,1,1,2,3,1};
static uint8_t lang[]={4,3,9,4};
static uint8_t string[128];
static uint8_t* desc_device(USBD_SpeedTypeDef speed,uint16_t* n){(void)speed;*n=sizeof(device_desc);return device_desc;}
static uint8_t* desc_lang(USBD_SpeedTypeDef speed,uint16_t* n){(void)speed;*n=sizeof(lang);return lang;}
static uint8_t* str(const char* s,uint16_t* n){USBD_GetString((uint8_t*)s,string,n);return string;}
#define DESC(name,value) static uint8_t* name(USBD_SpeedTypeDef speed,uint16_t* n){(void)speed;return str(value,n);}
DESC(manufacturer,"H743 development")
#ifdef H743_LCD
DESC(product,"H743 LCD diagnostics")
#else
DESC(product,"H743 CDC probe")
#endif
DESC(serial,"H743-PROBE")
DESC(config,"CDC")
DESC(interface,"CDC ACM")
static USBD_DescriptorsTypeDef descriptors={desc_device,desc_lang,manufacturer,product,serial,config,interface};
static int8_t cdc_init(void){
    generation++;pending=false;configured=true;terminal_open=false;
    USBD_CDC_SetTxBuffer(&usb,tx,0);
    USBD_CDC_SetRxBuffer(&usb,rx);
    return USBD_OK;
}
static int8_t cdc_deinit(void){generation++;configured=false;pending=false;terminal_open=false;return USBD_OK;}
static int8_t cdc_control(uint8_t cmd,uint8_t* buf,uint16_t len){
    if(cmd==CDC_SET_LINE_CODING && len==7) memcpy(line,buf,7);
    if(cmd==CDC_GET_LINE_CODING && len==7) memcpy(buf,line,7);
    if(cmd==CDC_SET_CONTROL_LINE_STATE && len==0U && buf!=NULL) {
        const USBD_SetupReqTypedef* request=(const USBD_SetupReqTypedef*)buf;
        terminal_open=(request->wValue&1U)!=0U;
    }
    return USBD_OK;
}
void h743_usb_log(const char* message){
    if(log_stream==NULL || message==NULL) return;
    taskENTER_CRITICAL();
    (void)xStreamBufferSend(log_stream,(const void*)message,strlen(message),0U);
    taskEXIT_CRITICAL();
}
static int8_t cdc_receive(uint8_t* buf,uint32_t* len){
    (void)buf;
    if(*len>sizeof(rx) || pending) return USBD_FAIL;
    length=(uint16_t)*len;pending=true;
    /* NAK next packet until task has transmitted this one. */
    return USBD_OK;
}
static int8_t cdc_tx_complete(uint8_t* buf,uint32_t* len,uint8_t ep){
    (void)buf;(void)len;(void)ep;return USBD_OK;
}
static USBD_CDC_ItfTypeDef iface={cdc_init,cdc_deinit,cdc_control,cdc_receive,cdc_tx_complete};
void HAL_PCD_MspInit(PCD_HandleTypeDef* h){
    if(h->Instance!=USB_OTG_FS)return;
    __HAL_RCC_GPIOA_CLK_ENABLE();
    HAL_PWREx_EnableUSBVoltageDetector();
    GPIO_InitTypeDef g={.Pin=GPIO_PIN_11|GPIO_PIN_12,.Mode=GPIO_MODE_AF_PP,
        .Pull=GPIO_NOPULL,.Speed=GPIO_SPEED_FREQ_VERY_HIGH,.Alternate=GPIO_AF10_OTG2_FS};
    HAL_GPIO_Init(GPIOA,&g);
    __HAL_RCC_USB_OTG_FS_CLK_ENABLE();
    HAL_NVIC_SetPriority(OTG_FS_IRQn,6,0);
    HAL_NVIC_EnableIRQ(OTG_FS_IRQn);
}
void OTG_FS_IRQHandler(void){HAL_PCD_IRQHandler(&pcd);}
void HAL_PCD_SetupStageCallback(PCD_HandleTypeDef* h){USBD_LL_SetupStage(h->pData,(uint8_t*)h->Setup);}
void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef* h,uint8_t ep){USBD_LL_DataOutStage(h->pData,ep,h->OUT_ep[ep].xfer_buff);}
void HAL_PCD_DataInStageCallback(PCD_HandleTypeDef* h,uint8_t ep){USBD_LL_DataInStage(h->pData,ep,h->IN_ep[ep].xfer_buff);}
void HAL_PCD_ResetCallback(PCD_HandleTypeDef* h){configured=false;pending=false;terminal_open=false;generation++;USBD_LL_SetSpeed(h->pData,USBD_SPEED_FULL);USBD_LL_Reset(h->pData);}
void HAL_PCD_SuspendCallback(PCD_HandleTypeDef* h){USBD_LL_Suspend(h->pData);}
void HAL_PCD_ResumeCallback(PCD_HandleTypeDef* h){USBD_LL_Resume(h->pData);}
void HAL_PCD_ConnectCallback(PCD_HandleTypeDef* h){USBD_LL_DevConnected(h->pData);}
void HAL_PCD_DisconnectCallback(PCD_HandleTypeDef* h){configured=false;pending=false;terminal_open=false;generation++;USBD_LL_DevDisconnected(h->pData);}
static USBD_StatusTypeDef status(HAL_StatusTypeDef s){return s==HAL_OK?USBD_OK:USBD_FAIL;}
USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef* d){
    pcd.Instance=USB_OTG_FS;pcd.Init.dev_endpoints=6;pcd.Init.speed=PCD_SPEED_FULL;
    pcd.Init.dma_enable=DISABLE;pcd.Init.phy_itface=PCD_PHY_EMBEDDED;
    pcd.Init.Sof_enable=DISABLE;pcd.Init.low_power_enable=DISABLE;
    pcd.Init.lpm_enable=DISABLE;pcd.Init.battery_charging_enable=DISABLE;
    pcd.Init.vbus_sensing_enable=DISABLE;pcd.Init.use_dedicated_ep1=DISABLE;
    pcd.pData=d;d->pData=&pcd;
    if(HAL_PCD_Init(&pcd)!=HAL_OK)return USBD_FAIL;
    HAL_PCDEx_SetRxFiFo(&pcd,128);
    HAL_PCDEx_SetTxFiFo(&pcd,0,64);
    HAL_PCDEx_SetTxFiFo(&pcd,1,64);
    HAL_PCDEx_SetTxFiFo(&pcd,2,16);
    return USBD_OK;
}
USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef* d){return status(HAL_PCD_DeInit(d->pData));}
USBD_StatusTypeDef USBD_LL_Start(USBD_HandleTypeDef* d){return status(HAL_PCD_Start(d->pData));}
USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef* d){return status(HAL_PCD_Stop(d->pData));}
USBD_StatusTypeDef USBD_LL_OpenEP(USBD_HandleTypeDef* d,uint8_t ep,uint8_t type,uint16_t mps){return status(HAL_PCD_EP_Open(d->pData,ep,mps,type));}
USBD_StatusTypeDef USBD_LL_CloseEP(USBD_HandleTypeDef* d,uint8_t ep){return status(HAL_PCD_EP_Close(d->pData,ep));}
USBD_StatusTypeDef USBD_LL_FlushEP(USBD_HandleTypeDef* d,uint8_t ep){return status(HAL_PCD_EP_Flush(d->pData,ep));}
USBD_StatusTypeDef USBD_LL_StallEP(USBD_HandleTypeDef* d,uint8_t ep){return status(HAL_PCD_EP_SetStall(d->pData,ep));}
USBD_StatusTypeDef USBD_LL_ClearStallEP(USBD_HandleTypeDef* d,uint8_t ep){return status(HAL_PCD_EP_ClrStall(d->pData,ep));}
uint8_t USBD_LL_IsStallEP(USBD_HandleTypeDef* d,uint8_t ep){PCD_HandleTypeDef* h=d->pData;return ep&0x80?h->IN_ep[ep&15].is_stall:h->OUT_ep[ep&15].is_stall;}
USBD_StatusTypeDef USBD_LL_SetUSBAddress(USBD_HandleTypeDef* d,uint8_t a){return status(HAL_PCD_SetAddress(d->pData,a));}
USBD_StatusTypeDef USBD_LL_Transmit(USBD_HandleTypeDef* d,uint8_t ep,uint8_t* b,uint32_t n){return status(HAL_PCD_EP_Transmit(d->pData,ep,b,n));}
USBD_StatusTypeDef USBD_LL_PrepareReceive(USBD_HandleTypeDef* d,uint8_t ep,uint8_t* b,uint32_t n){return status(HAL_PCD_EP_Receive(d->pData,ep,b,n));}
uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef* d,uint8_t ep){return HAL_PCD_EP_GetRxCount(d->pData,ep);}
void USBD_LL_Delay(uint32_t ms){HAL_Delay(ms);}
static void probe(void* arg){
    (void)arg;
    RCC_OscInitTypeDef osc={.OscillatorType=RCC_OSCILLATORTYPE_HSI48,.HSI48State=RCC_HSI48_ON,.PLL.PLLState=RCC_PLL_NONE};
    RCC_PeriphCLKInitTypeDef clk={.PeriphClockSelection=RCC_PERIPHCLK_USB,.UsbClockSelection=RCC_USBCLKSOURCE_HSI48};
    if(HAL_RCC_OscConfig(&osc)!=HAL_OK || HAL_RCCEx_PeriphCLKConfig(&clk)!=HAL_OK ||
       USBD_Init(&usb,&descriptors,0)!=USBD_OK ||
       USBD_RegisterClass(&usb,&USBD_CDC)!=USBD_OK ||
       USBD_CDC_RegisterInterface(&usb,&iface)!=USBD_OK || USBD_Start(&usb)!=USBD_OK){
        h743_usb_result=1;vTaskDelete(NULL);return;
    }
    h743_usb_result=0x55534249U;
#ifdef H743_LCD
    h743_usb_log("H743 USB CDC ready; open the COM port at 115200 baud.\r\n");
#endif
    bool sending=false,waiting_for_dfu=false;uint32_t epoch=0;
    bool sending_log=false;
    for(;;){
        bool enter_rom_dfu=false;
        taskENTER_CRITICAL();
        USBD_CDC_HandleTypeDef* cls=usb.pClassData;
        if(!configured || epoch!=generation){sending=false;sending_log=false;waiting_for_dfu=false;epoch=generation;}
        if(configured && cls && pending && !sending){
            uint16_t tx_length=length;
            waiting_for_dfu=h743_usb_dfu_command_matches(rx,tx_length);
            sending_log=false;
            if(waiting_for_dfu){
                static const uint8_t response[]="Entering ROM DFU\r\n";
                tx_length=sizeof(response)-1U;
                memcpy(tx,response,tx_length);
            }else{
                memcpy(tx,rx,tx_length);
            }
            USBD_CDC_SetTxBuffer(&usb,tx,tx_length);
            sending=USBD_CDC_TransmitPacket(&usb)==USBD_OK;
            if(!sending) waiting_for_dfu=false;
        }else if(configured && terminal_open && cls && !sending){
            uint32_t tx_length=xStreamBufferReceive(log_stream,tx,sizeof(tx),0U);
            if(tx_length!=0U){
                USBD_CDC_SetTxBuffer(&usb,tx,tx_length);
                sending=USBD_CDC_TransmitPacket(&usb)==USBD_OK;
                sending_log=sending;
            }
        }else if(configured && cls && sending && !cls->TxState){
            sending=false;
            if(waiting_for_dfu){
                pending=false;
                waiting_for_dfu=false;
                enter_rom_dfu=true;
            }else if(!sending_log){
                pending=false;
                USBD_CDC_SetRxBuffer(&usb,rx);
                USBD_CDC_ReceivePacket(&usb);
                h743_usb_result=0x4543484FU;
            }else{
                sending_log=false;
                if(!pending){
                    USBD_CDC_SetRxBuffer(&usb,rx);
                    USBD_CDC_ReceivePacket(&usb);
                }
            }
        }
        taskEXIT_CRITICAL();
        if(enter_rom_dfu){
            vTaskDelay(pdMS_TO_TICKS(100U));
            h743_rom_dfu_request();
        }
        vTaskDelay(1);
    }
}
void h743_usb_probe_start(void){
    log_stream=xStreamBufferCreate(1024U,1U);
    configASSERT(log_stream);
    configASSERT(xTaskCreate(probe,"CDCProbe",1024,NULL,3,NULL)==pdPASS);
}
