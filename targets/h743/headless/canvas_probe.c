/* Single-owner upstream Canvas test, not the full GUI service. */
#include "gui/canvas_i.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include "virtual_input.h"
#include <furi.h>
static unsigned input_count;
static void input_received(const void* message,void* context) {
    (void)context; const InputEvent* e=message;
    configASSERT(e->key==InputKeyOk); input_count++;
}
volatile uint32_t h743_canvas_result;
uint8_t h743_canvas_frame[1024];
static void committed(uint8_t* data,size_t size,CanvasOrientation orientation,void* context) {
    (void)context;
    configASSERT(size==sizeof(h743_canvas_frame));
    configASSERT(orientation==CanvasOrientationHorizontal);
    memcpy(h743_canvas_frame,data,size);
    h743_canvas_result=0x43414E56U;
}
static void probe(void* arg) {
    (void)arg;
    h743_input_init();
    FuriPubSub* input=furi_record_open(RECORD_INPUT_EVENTS);
    FuriPubSubSubscription* sub=furi_pubsub_subscribe(input,input_received,NULL);
    configASSERT(h743_input_submit(InputKeyOk,InputTypePress));
    configASSERT(h743_input_submit(InputKeyOk,InputTypeRelease));
    configASSERT(h743_input_submit(InputKeyOk,InputTypeShort));
    configASSERT(input_count==3);
    furi_pubsub_unsubscribe(input,sub);
    furi_record_close(RECORD_INPUT_EVENTS);
    Canvas* c=canvas_init();
    canvas_frame_set(c,0,0,128,64);
    canvas_add_framebuffer_callback(c,committed,NULL);
    canvas_reset(c);
    canvas_draw_frame(c,0,0,128,64);
    canvas_draw_str(c,8,18,"H743 Headless");
    canvas_draw_str(c,8,34,"Canvas test");
    canvas_commit(c);
    canvas_remove_framebuffer_callback(c,committed,NULL);
    canvas_free(c);
    vTaskDelete(NULL);
}
void h743_canvas_probe_start(void) {configASSERT(xTaskCreate(probe,"CanvasProbe",1536,NULL,3,NULL)==pdPASS);}
