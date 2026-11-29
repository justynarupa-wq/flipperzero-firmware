/* Conservative HSI boot and wired expansion heartbeat test; no RPC. */
#include "stm32h7xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "stream_buffer.h"
#include "h743_serial.h"
#ifdef H743_FURI_SMOKE
#include "furi_smoke.h"
#endif
#include "expansion_protocol.h"
static QueueHandle_t activity;
static TickType_t deadline;
void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack, uint32_t *size) {
    static StaticTask_t idle_tcb;
    static StackType_t idle_stack[configMINIMAL_STACK_SIZE];
    *tcb = &idle_tcb;
    *stack = idle_stack;
    *size = configMINIMAL_STACK_SIZE;
}
void vApplicationGetTimerTaskMemory(StaticTask_t **tcb, StackType_t **stack, uint32_t *size) {
    static StaticTask_t timer_tcb;
    static StackType_t timer_stack[configTIMER_TASK_STACK_DEPTH];
    *tcb = &timer_tcb;
    *stack = timer_stack;
    *size = configTIMER_TASK_STACK_DEPTH;
}
void bringup_panic(void) { __disable_irq(); for (;;) { __NOP(); } }
void vApplicationMallocFailedHook(void) { bringup_panic(); }
void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
    (void)task; (void)name; bringup_panic();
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
    GPIOE->MODER = (GPIOE->MODER & ~(3U<<6)) | (1U<<6);
    h743_serial_init();
}
static size_t read_cb(uint8_t *dst, size_t n, void *ctx) {
    (void)ctx;
    return h743_serial_read(dst,n,deadline);
}
static size_t write_cb(const uint8_t *src, size_t n, void *ctx) {
    (void)ctx;
    return h743_serial_write(src,n,xTaskGetTickCount()+pdMS_TO_TICKS(100));
}
static bool send_frame(const ExpansionFrame *f) {
    if(expansion_protocol_encode(f,write_cb,NULL)!=ExpansionProtocolStatusOk) return false;
    return h743_serial_drain(xTaskGetTickCount()+pdMS_TO_TICKS(100));
}
static bool receive_frame(ExpansionFrame *f) {
    deadline=xTaskGetTickCount()+pdMS_TO_TICKS(EXPANSION_PROTOCOL_TIMEOUT_MS);
    return expansion_protocol_decode(f,read_cb,NULL)==ExpansionProtocolStatusOk;
}
static void bridge_task(void *arg) {
    (void)arg;
    const ExpansionFrame heartbeat={.header.type=ExpansionFrameTypeHeartbeat};
    for (;;) {
        h743_serial_baud(9600);
        ExpansionFrame f={0};
        if(send_frame(&heartbeat) && receive_frame(&f) &&
           f.header.type==ExpansionFrameTypeBaudRate && f.content.baud_rate.baud==115200) {
            const ExpansionFrame ok={.header.type=ExpansionFrameTypeStatus,.content.status.error=ExpansionFrameErrorNone};
            if(send_frame(&ok)) {
                h743_serial_baud(115200);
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
#ifdef H743_FURI_RUNTIME
        extern volatile uint32_t h743_runtime_result;
        if(h743_runtime_result == 0x46555249U) {
            GPIOE->ODR ^= 1U<<3;
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
#endif
        bool linked=xQueueReceive(activity,&signal,pdMS_TO_TICKS(500))==pdTRUE;
        GPIOE->ODR ^= 1U<<3;
        vTaskDelay(pdMS_TO_TICKS(linked?50:500));
    }
}
int main(void) {
#ifdef H743_RPC
    extern void h743_dfu_boot_if_requested(void);
    h743_dfu_boot_if_requested();
#endif
    board_init();
    activity=xQueueCreate(1,sizeof(uint8_t)); configASSERT(activity);
    configASSERT(xTaskCreate(bridge_task,"bridge",512,NULL,2,NULL)==pdPASS);
    configASSERT(xTaskCreate(led_task,"led",256,NULL,2,NULL)==pdPASS);
#ifdef H743_FURI_RUNTIME
    extern void h743_runtime_start(void);
    h743_runtime_start();
#elif defined(H743_FURI_SMOKE)
    h743_furi_smoke_start();
#endif
#if defined(H743_SD) && !defined(H743_RPC)
    extern void h743_sd_probe_start(void);
    h743_sd_probe_start();
#endif
#ifdef H743_USB
    extern void h743_usb_probe_start(void);
    h743_usb_probe_start();
#endif
#ifdef H743_CANVAS
    extern void h743_canvas_probe_start(void);
    h743_canvas_probe_start();
#elif defined(H743_HEADLESS)
    extern void h743_gui_probe_start(void);
    h743_gui_probe_start();
#endif
    vTaskStartScheduler(); bringup_panic();
    return 0;
}
