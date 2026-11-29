#include "furi.h"
#include <furi_hal_cortex.h>
#include <furi_hal_rtc.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
volatile uint32_t h743_runtime_result;
static void stop_loop(void* context) {furi_event_loop_stop(context);}
static int32_t worker(void* context) {
    (void)context;
    char* p=malloc(8);memcpy(p,"FURI",5);p=realloc(p,64);
    furi_check(strcmp(p,"FURI")==0);free(p);
    FuriEventLoop* loop=furi_event_loop_alloc();
    furi_event_loop_pend_callback(loop,stop_loop,loop);
    furi_event_loop_run(loop);
    furi_event_loop_free(loop);
    FuriHalCortexTimer timer=furi_hal_cortex_timer_get(100);
    furi_hal_cortex_timer_wait(timer);
    return 42;
}
static void scrub(void* context) {(void)context;furi_background();}
static void supervisor(void* context) {
    (void)context;
    FuriThread* t=furi_thread_alloc_ex("H743Worker",4096,worker,NULL);
    furi_thread_enable_heap_trace(t);
    furi_thread_start(t);
    furi_check(furi_thread_join(t));
    furi_check(furi_thread_get_return_code(t)==42);
    furi_check(furi_thread_get_heap_size(t)==0);
    furi_thread_free(t);
    h743_runtime_result=0x46555249U;
    vTaskDelete(NULL);
}
void h743_runtime_start(void) {
    furi_hal_cortex_init_early();
    furi_hal_rtc_init_early();
    furi_init();
    furi_check(xTaskCreate(scrub,"FuriScrub",1024,NULL,18,NULL)==pdPASS);
    furi_check(xTaskCreate(supervisor,"FuriTest",1024,NULL,4,NULL)==pdPASS);
}
