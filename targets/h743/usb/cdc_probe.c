/* Development CDC echo only; no RPC or official Flipper device identity. */
#include "stm32h7xx_hal.h"
#include "usbd_core.h"
#include "usbd_cdc.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#ifdef H743_RPC
#include "rpc_transport.h"
#endif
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
#ifdef H743_RPC
static volatile bool terminal_open, rx_armed;
#endif
static volatile uint32_t generation;
static volatile uint16_t length;
volatile uint32_t h743_usb_result;
volatile uint32_t h743_usb_stack_free_words;
static uint8_t line[7]={0x00,0xC2,0x01,0,0,0,8};
static uint8_t device_desc[]={18,1,0,2,2,0,0,64,H743_USB_VID&255,H743_USB_VID>>8,H743_USB_PID&255,H743_USB_PID>>8,0,1,1,2,3,1};
static uint8_t lang[]={4,3,9,4};
static uint8_t string[128];
static uint8_t* desc_device(USBD_SpeedTypeDef speed,uint16_t* n){(void)speed;*n=sizeof(device_desc);return device_desc;}
static uint8_t* desc_lang(USBD_SpeedTypeDef speed,uint16_t* n){(void)speed;*n=sizeof(lang);return lang;}
static uint8_t* str(const char* s,uint16_t* n){USBD_GetString((uint8_t*)s,string,n);return string;}
#define DESC(name,value) static uint8_t* name(USBD_SpeedTypeDef speed,uint16_t* n){(void)speed;return str(value,n);}
#ifdef H743_RPC
DESC(manufacturer,"Flipper Devices Inc.")
DESC(product,"Flipper Control Virtual ComPort")
#else
DESC(manufacturer,"H743 development")
DESC(product,"H743 CDC probe")
#endif
DESC(serial,"H743-PROBE")
DESC(config,"CDC")
DESC(interface,"CDC ACM")
static USBD_DescriptorsTypeDef descriptors={desc_device,desc_lang,manufacturer,product,serial,config,interface};
static int8_t cdc_init(void){
    generation++;pending=false;configured=true;
#ifdef H743_RPC
    terminal_open=false;rx_armed=true;
#endif
    USBD_CDC_SetTxBuffer(&usb,tx,0);
    USBD_CDC_SetRxBuffer(&usb,rx);
    return USBD_OK;
}
static int8_t cdc_deinit(void){generation++;configured=false;pending=false;
#ifdef H743_RPC
    terminal_open=false;rx_armed=false;
#endif
    return USBD_OK;}
static int8_t cdc_control(uint8_t cmd,uint8_t* buf,uint16_t len){
    if(cmd==CDC_SET_LINE_CODING && len==7) memcpy(line,buf,7);
    if(cmd==CDC_GET_LINE_CODING && len==7) memcpy(buf,line,7);
#ifdef H743_RPC
    if(cmd==CDC_SET_CONTROL_LINE_STATE && len==0) {
        const USBD_SetupReqTypedef* req=(const USBD_SetupReqTypedef*)buf;
        bool open=(req->wValue & 1U)!=0;
        if(open!=terminal_open) {terminal_open=open;generation++;pending=false;}
    }
#endif
    return USBD_OK;
}
static int8_t cdc_receive(uint8_t* buf,uint32_t* len){
    (void)buf;
#ifdef H743_RPC
    rx_armed=false;
#endif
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
void HAL_PCD_ResetCallback(PCD_HandleTypeDef* h){configured=false;pending=false;generation++;USBD_LL_SetSpeed(h->pData,USBD_SPEED_FULL);USBD_LL_Reset(h->pData);}
void HAL_PCD_SuspendCallback(PCD_HandleTypeDef* h){USBD_LL_Suspend(h->pData);}
void HAL_PCD_ResumeCallback(PCD_HandleTypeDef* h){USBD_LL_Resume(h->pData);}
void HAL_PCD_ConnectCallback(PCD_HandleTypeDef* h){USBD_LL_DevConnected(h->pData);}
void HAL_PCD_DisconnectCallback(PCD_HandleTypeDef* h){configured=false;pending=false;generation++;USBD_LL_DevDisconnected(h->pData);}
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
#ifdef H743_RPC
    static H743RpcTransport transport;
    uint8_t packet[64]; size_t offset=0, sent=0;
    bool sending=false, rearm=false; uint32_t epoch=0;
    h743_rpc_transport_reset(&transport);
    for(;;) {
        taskENTER_CRITICAL();
        const uint32_t current=generation;
        const bool connected=configured && terminal_open;
        taskEXIT_CRITICAL();
        if(!connected || current!=epoch) {
            h743_rpc_transport_abort(&transport);
            offset=sent=0; sending=false; rearm=connected; epoch=current;
            if(connected) {
                static const char prompt[]="\r\n\r\n>: ";
                memcpy(transport.output,prompt,sizeof(prompt)-1);
                transport.output_length=sizeof(prompt)-1;
            }
            vTaskDelay(1); continue;
        }
        size_t received=0;
        taskENTER_CRITICAL();
        if(configured && generation==epoch && pending && !rearm && !sending &&
           offset==transport.output_length) {
            received=length; memcpy(packet,rx,received); pending=false; rearm=true;
        }
        taskEXIT_CRITICAL();
        if(rearm && received) {
            transport.output_length=0; offset=0;
            if(!h743_rpc_transport_feed(&transport,packet,received)) {
                h743_rpc_transport_abort(&transport);
            }
        }
        taskENTER_CRITICAL();
        USBD_CDC_HandleTypeDef* cls=usb.pClassData;
        if(configured && generation==epoch && cls) {
            if(sending && !cls->TxState) {offset+=sent; sending=false;}
            if(!sending && offset<transport.output_length) {
                sent=transport.output_length-offset;
                if(sent>sizeof(tx)) sent=sizeof(tx);
                memcpy(tx,transport.output+offset,sent);
                USBD_CDC_SetTxBuffer(&usb,tx,sent);
                sending=USBD_CDC_TransmitPacket(&usb)==USBD_OK;
            } else if(!sending && rearm && !transport.read_active && !transport.list_active && !transport.md5_active && offset==transport.output_length) {
                transport.output_length=0; offset=0;
                if(!pending && !rx_armed) {
                    USBD_CDC_SetRxBuffer(&usb,rx);
                    if(USBD_CDC_ReceivePacket(&usb)==USBD_OK) rx_armed=true;
                }
                if(pending || rx_armed) rearm=false;
            }
        }
        taskEXIT_CRITICAL();
        if(!sending && (transport.read_active || transport.list_active || transport.md5_active) && offset==transport.output_length) {
            transport.output_length=0; offset=0;
            if(!h743_rpc_transport_pump(&transport)) h743_rpc_transport_abort(&transport);
        }
        if(transport.dfu_requested && !sending && offset==transport.output_length) {
            extern void h743_request_dfu(void);
            h743_request_dfu();
        }
        h743_usb_stack_free_words=uxTaskGetStackHighWaterMark(NULL);
        vTaskDelay(1);
    }
#else
    bool sending=false;uint32_t epoch=0;
    for(;;){
        taskENTER_CRITICAL();
        USBD_CDC_HandleTypeDef* cls=usb.pClassData;
        if(!configured || epoch!=generation){sending=false;epoch=generation;}
        if(configured && cls && pending && !sending){
            memcpy(tx,rx,length);
            USBD_CDC_SetTxBuffer(&usb,tx,length);
            sending=USBD_CDC_TransmitPacket(&usb)==USBD_OK;
        }else if(configured && cls && sending && !cls->TxState){
            sending=false;pending=false;
            USBD_CDC_SetRxBuffer(&usb,rx);
            USBD_CDC_ReceivePacket(&usb);
            h743_usb_result=0x4543484FU;
        }
        taskEXIT_CRITICAL();
        vTaskDelay(1);
    }
#endif
}
/* FatFs LFN stat and protobuf decoding can nest over 4 KiB of stack. */
void h743_usb_probe_start(void){configASSERT(xTaskCreate(probe,"CDCProbe",2048,NULL,3,NULL)==pdPASS);}
