#include "furi.h"
#include "core/memmgr.h"
#include "core/mutex.h"
#include "core/semaphore.h"
#include "core/event_flag.h"
#include "core/record.h"
#include "core/timer.h"
#include <furi_hal_cortex.h>
#include <furi_hal_interrupt.h>
#include <furi_hal_memory.h>
#include <furi_hal_rtc.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
volatile uint32_t h743_runtime_result;
#ifndef H743_FLIPPER_UI
static void stop_loop(void* context) {furi_event_loop_stop(context);}

static void release_semaphore(void* context) {
    furi_check(furi_semaphore_release(context)==FuriStatusOk);
}

static int32_t worker(void* context) {
    (void)context;
    FuriMutex* mutex=furi_mutex_alloc(FuriMutexTypeNormal);
    furi_check(mutex);
    furi_check(furi_mutex_acquire(mutex,FuriWaitForever)==FuriStatusOk);
    furi_check(furi_mutex_get_owner(mutex)==furi_thread_get_current_id());
    furi_check(furi_mutex_release(mutex)==FuriStatusOk);
    furi_mutex_free(mutex);

    FuriSemaphore* semaphore=furi_semaphore_alloc(1,0);
    furi_check(semaphore);
    furi_check(furi_semaphore_release(semaphore)==FuriStatusOk);
    furi_check(furi_semaphore_acquire(semaphore,FuriWaitForever)==FuriStatusOk);

    FuriEventFlag* event_flag=furi_event_flag_alloc();
    furi_check(event_flag);
    furi_check(furi_event_flag_set(event_flag,1)==1);
    furi_check(furi_event_flag_wait(event_flag,1,FuriFlagWaitAny,FuriWaitForever)==1);
    furi_check(furi_event_flag_get(event_flag)==0);
    furi_check(furi_event_flag_set(event_flag,1)==1);
    furi_check(furi_event_flag_clear(event_flag,1)==1);
    furi_check(furi_event_flag_get(event_flag)==0);
    furi_event_flag_free(event_flag);

    int record_value=42;
    furi_record_create("h743:test",&record_value);
    furi_check(furi_record_open("h743:test")==((void*)&record_value));
    furi_record_close("h743:test");
    furi_check(furi_record_destroy("h743:test"));

    char* p=malloc(8);
    furi_check(p);
    memcpy(p,"FURI",5);
    p=realloc(p,64);
    furi_check(p && strcmp(p,"FURI")==0);
    free(p);
    uint32_t* zeroed=calloc(4,sizeof(uint32_t));
    furi_check(zeroed);
    for(size_t i=0;i<4;i++) furi_check(zeroed[i]==0);
    free(zeroed);
    void* aligned=aligned_malloc(64,32);
    furi_check(aligned && ((uintptr_t)aligned%32)==0);
    aligned_free(aligned);
    char* copy=strdup("H743");
    furi_check(copy && strcmp(copy,"H743")==0);
    free(copy);
    FuriEventLoop* loop=furi_event_loop_alloc();
    furi_event_loop_pend_callback(loop,stop_loop,loop);
    furi_event_loop_run(loop);
    furi_event_loop_free(loop);

    FuriTimer* software_timer=furi_timer_alloc(
        release_semaphore,FuriTimerTypeOnce,semaphore);
    furi_check(software_timer);
    furi_check(furi_timer_start(software_timer,pdMS_TO_TICKS(2))==FuriStatusOk);
    furi_check(furi_semaphore_acquire(semaphore,pdMS_TO_TICKS(100))==FuriStatusOk);
    furi_timer_free(software_timer);
    furi_semaphore_free(semaphore);

    FuriHalCortexTimer cortex_timer=furi_hal_cortex_timer_get(100);
    furi_hal_cortex_timer_wait(cortex_timer);
    const uint32_t isr_time_before=furi_hal_interrupt_get_time_in_isr_total();
    vTaskDelay(pdMS_TO_TICKS(2));
    furi_check(furi_hal_interrupt_get_time_in_isr_total()!=isr_time_before);
    return 42;
}
#endif
static void scrub(void* context) {(void)context;furi_background();}
#ifndef H743_FLIPPER_UI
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
#endif
void h743_furi_runtime_init(void) {
    furi_hal_cortex_init_early();
    furi_hal_rtc_init_early();
    furi_hal_memory_init();
    furi_init();
    furi_check(xTaskCreate(scrub,"FuriScrub",1024,NULL,18,NULL)==pdPASS);
}

void h743_runtime_start(void) {
#ifdef H743_FLIPPER_UI
    extern void h743_flipper_desktop_start(void);
    h743_flipper_desktop_start();
#else
    h743_furi_runtime_init();
    const size_t pool_free=furi_hal_memory_get_free();
    void* pool_allocation=furi_hal_memory_alloc(24);
    furi_check(pool_allocation && ((uintptr_t)pool_allocation%32)==0);
    furi_check(furi_hal_memory_get_free()<pool_free);
    furi_check(xTaskCreate(supervisor,"FuriTest",1024,NULL,4,NULL)==pdPASS);
#endif
}
