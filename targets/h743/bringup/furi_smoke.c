/* Exercises upstream Furi primitives, not the complete Furi scheduler. */
#include "stm32h7xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "core/mutex.h"
#include "core/semaphore.h"
#include "core/event_flag.h"
#include "core/record.h"
#include "furi_smoke.h"

static FuriMutex* mutex;
static FuriSemaphore* done;
static FuriEventFlag* event;
static unsigned shared;
volatile unsigned h743_furi_smoke_result;
static void producer(void* arg) {
    (void)arg;
    configASSERT(furi_mutex_acquire(mutex,100)==FuriStatusOk);
    shared=42;
    configASSERT(furi_mutex_release(mutex)==FuriStatusOk);
    furi_record_create("h743.smoke",&shared);
    furi_event_flag_set(event,1);
    configASSERT(furi_semaphore_release(done)==FuriStatusOk);
    vTaskDelete(NULL);
}
static void consumer(void* arg) {
    (void)arg;
    configASSERT(furi_semaphore_acquire(done,1000)==FuriStatusOk);
    configASSERT(furi_event_flag_wait(event,1,FuriFlagWaitAny,100)==1);
    unsigned* value=furi_record_open("h743.smoke");
    configASSERT(furi_mutex_acquire(mutex,100)==FuriStatusOk);
    configASSERT(*value==42);
    configASSERT(furi_mutex_release(mutex)==FuriStatusOk);
    furi_record_close("h743.smoke");
    h743_furi_smoke_result=0x46555249U;
    vTaskDelete(NULL);
}
void h743_furi_smoke_start(void) {
    furi_record_init();
    mutex=furi_mutex_alloc(FuriMutexTypeNormal);
    done=furi_semaphore_alloc(1,0);
    event=furi_event_flag_alloc();
    configASSERT(xTaskCreate(consumer,"furi_consumer",512,NULL,4,NULL)==pdPASS);
    configASSERT(xTaskCreate(producer,"furi_producer",512,NULL,3,NULL)==pdPASS);
}
