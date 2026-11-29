/* Limited smoke-test support. Do not link into full Furi runtime. */
#include <stdlib.h>
#include <string.h>
#include "stm32h7xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "core/event_loop_link_i.h"
#include "core/check.h"
#include "core/kernel.h"
extern void bringup_panic(void);
FURI_NORETURN void __furi_crash_implementation(void) {
    bringup_panic(); __builtin_unreachable();
}
FURI_NORETURN void __furi_halt_implementation(void) {
    bringup_panic(); __builtin_unreachable();
}
bool furi_kernel_is_irq_or_masked(void) {
    return __get_IPSR()!=0 || __get_PRIMASK()!=0;
}
/* Fail closed: no EventLoop subscriptions supported by this limited image. */
void furi_event_loop_link_notify(FuriEventLoopLink* link,FuriEventLoopEvent event) {
    (void)event;
    configASSERT(link && !link->item_in && !link->item_out);
}
/* Upstream Furi assumes zeroed malloc. Keep allocation in FreeRTOS heap. */
void* malloc(size_t n) {
    if(!n) n=1;
    void* p=pvPortMalloc(n);
    configASSERT(p);
    memset(p,0,n);
    return p;
}
void free(void* p) { vPortFree(p); }
char* strdup(const char* s) {
    size_t n=strlen(s)+1;
    char* p=malloc(n);
    memcpy(p,s,n);
    return p;
}
