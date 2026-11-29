/* Conservative HSI boot and wired expansion heartbeat test; no RPC. */
#include "stm32h7xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "expansion_protocol.h"
static QueueHandle_t activity;
static TickType_t deadline;
void bringup_panic(void) { __disable_irq(); for (;;) { __NOP(); } }
void vApplicationMallocFailedHook(void) { bringup_panic(); }
void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
    (void)task; (void)name; bringup_panic();
}
static void uart_baud(uint32_t baud) {
    USART1->CR1 = 0;
    /* USART16 clock explicitly selected as HSI below (64 MHz). */
    USART1->BRR = (64000000U + baud/2U)/baud;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}
static void board_init(void) {
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) {}
    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != 0) {}
    RCC->CR &= ~RCC_CR_HSIDIV;
    while (!(RCC->CR & RCC_CR_HSIDIVF)) {}
    SystemCoreClockUpdate();
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;
    RCC->D2CCIP2R = (RCC->D2CCIP2R & ~RCC_D2CCIP2R_USART16SEL) |
        (3U << RCC_D2CCIP2R_USART16SEL_Pos);
    GPIOA->MODER = (GPIOA->MODER & ~((3U<<18)|(3U<<20))) | (2U<<18)|(2U<<20);
    GPIOA->AFR[1] = (GPIOA->AFR[1] & ~((15U<<4)|(15U<<8))) | (7U<<4)|(7U<<8);
    GPIOE->MODER = (GPIOE->MODER & ~(3U<<6)) | (1U<<6);
    uart_baud(9600);
}
static size_t read_cb(uint8_t *dst, size_t n, void *ctx) {
    (void)ctx; size_t i=0;
    while(i<n) {
        if ((int32_t)(xTaskGetTickCount()-deadline)>=0) break;
        if (USART1->ISR & (USART_ISR_ORE|USART_ISR_FE|USART_ISR_NE)) {
            USART1->ICR = USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF;
            return 0;
        }
        if (USART1->ISR & USART_ISR_RXNE_RXFNE) dst[i++]=(uint8_t)USART1->RDR;
        else vTaskDelay(1);
    }
    return i;
}
static size_t write_cb(const uint8_t *src, size_t n, void *ctx) {
    (void)ctx; size_t i=0; TickType_t end=xTaskGetTickCount()+pdMS_TO_TICKS(100);
    while(i<n) {
        if ((int32_t)(xTaskGetTickCount()-end)>=0) break;
        if (USART1->ISR & USART_ISR_TXE_TXFNF) USART1->TDR=src[i++];
        else vTaskDelay(1);
    }
    return i;
}
static bool send_frame(const ExpansionFrame *f) {
    if(expansion_protocol_encode(f,write_cb,NULL)!=ExpansionProtocolStatusOk) return false;
    TickType_t end=xTaskGetTickCount()+pdMS_TO_TICKS(100);
    while(!(USART1->ISR & USART_ISR_TC)) {
        if((int32_t)(xTaskGetTickCount()-end)>=0) return false;
        vTaskDelay(1);
    }
    return true;
}
static bool receive_frame(ExpansionFrame *f) {
    deadline=xTaskGetTickCount()+pdMS_TO_TICKS(EXPANSION_PROTOCOL_TIMEOUT_MS);
    return expansion_protocol_decode(f,read_cb,NULL)==ExpansionProtocolStatusOk;
}
static void bridge_task(void *arg) {
    (void)arg;
    const ExpansionFrame heartbeat={.header.type=ExpansionFrameTypeHeartbeat};
    for (;;) {
        uart_baud(9600);
        ExpansionFrame f={0};
        if(send_frame(&heartbeat) && receive_frame(&f) &&
           f.header.type==ExpansionFrameTypeBaudRate && f.content.baud_rate.baud==115200) {
            const ExpansionFrame ok={.header.type=ExpansionFrameTypeStatus,.content.status.error=ExpansionFrameErrorNone};
            if(send_frame(&ok)) {
                uart_baud(115200);
                while(receive_frame(&f) && f.header.type==ExpansionFrameTypeHeartbeat && send_frame(&heartbeat)) {
                    uint8_t signal=1; xQueueOverwrite(activity,&signal);
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
static void led_task(void *arg) {
    (void)arg; uint8_t signal;
    for (;;) {
        bool linked=xQueueReceive(activity,&signal,pdMS_TO_TICKS(500))==pdTRUE;
        GPIOE->ODR ^= 1U<<3;
        vTaskDelay(pdMS_TO_TICKS(linked?50:500));
    }
}
int main(void) {
    board_init();
    activity=xQueueCreate(1,sizeof(uint8_t)); configASSERT(activity);
    configASSERT(xTaskCreate(bridge_task,"bridge",512,NULL,3,NULL)==pdPASS);
    configASSERT(xTaskCreate(led_task,"led",256,NULL,2,NULL)==pdPASS);
    vTaskStartScheduler(); bringup_panic();
    return 0;
}
