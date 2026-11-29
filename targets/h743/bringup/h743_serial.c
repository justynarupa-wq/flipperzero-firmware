#include "h743_serial.h"
#include "stm32h7xx.h"
#include "task.h"
#include "stream_buffer.h"
static StreamBufferHandle_t rx;
static volatile bool fault;
static TickType_t remaining(TickType_t deadline) {
    TickType_t now=xTaskGetTickCount();
    return (int32_t)(deadline-now)>0 ? deadline-now : 0;
}
void USART1_IRQHandler(void) {
    BaseType_t wake=pdFALSE;
    uint32_t status=USART1->ISR;
    if(status&(USART_ISR_ORE|USART_ISR_FE|USART_ISR_NE)) {
        USART1->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF;
        fault=true;
    }
    while(USART1->ISR&USART_ISR_RXNE_RXFNE) {
        uint8_t b=(uint8_t)USART1->RDR;
        if(xStreamBufferSendFromISR(rx,&b,1,&wake)!=1) fault=true;
    }
    portYIELD_FROM_ISR(wake);
}
void h743_serial_init(void) {
    rx=xStreamBufferCreate(512,1);
    configASSERT(rx);
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;
    RCC->D2CCIP2R=(RCC->D2CCIP2R & ~RCC_D2CCIP2R_USART16SEL) |
        (3U<<RCC_D2CCIP2R_USART16SEL_Pos);
    GPIOA->MODER=(GPIOA->MODER & ~((3U<<18)|(3U<<20)))|(2U<<18)|(2U<<20);
    GPIOA->AFR[1]=(GPIOA->AFR[1]&~((15U<<4)|(15U<<8)))|(7U<<4)|(7U<<8);
    NVIC_SetPriority(USART1_IRQn,configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
}
void h743_serial_baud(uint32_t baud) {
    NVIC_DisableIRQ(USART1_IRQn);
    USART1->CR1=0;
    xStreamBufferReset(rx);
    fault=false;
    USART1->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF;
    USART1->RQR=USART_RQR_RXFRQ;
    USART1->BRR=(64000000U+baud/2U)/baud;
    USART1->CR1=USART_CR1_TE|USART_CR1_RE|USART_CR1_RXNEIE_RXFNEIE|USART_CR1_UE;
    NVIC_ClearPendingIRQ(USART1_IRQn);
    NVIC_EnableIRQ(USART1_IRQn);
}
size_t h743_serial_read(uint8_t *dst,size_t n,TickType_t deadline) {
    size_t i=0;
    while(i<n && !fault) {
        TickType_t ticks=remaining(deadline);
        if(!ticks) break;
        i+=xStreamBufferReceive(rx,dst+i,n-i,ticks);
    }
    return fault?0:i;
}
size_t h743_serial_write(const uint8_t *src,size_t n,TickType_t deadline) {
    size_t i=0;
    while(i<n && remaining(deadline)) {
        if(USART1->ISR&USART_ISR_TXE_TXFNF) USART1->TDR=src[i++];
        else taskYIELD();
    }
    return i;
}
bool h743_serial_drain(TickType_t deadline) {
    while(!(USART1->ISR&USART_ISR_TC)) {
        if(!remaining(deadline)) return false;
        vTaskDelay(1);
    }
    return true;
}
