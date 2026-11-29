/* Single task owns virtual input. No RF, GPIO or privileged actions. */
#include "virtual_input.h"
#include <furi.h>
static FuriPubSub* events;
static uint32_t sequences[InputKeyMAX];
static uint32_t next_sequence;
static uint32_t released[InputKeyMAX];
void h743_input_init(void) {
    furi_check(!events);
    events=furi_pubsub_alloc();
    furi_record_create(RECORD_INPUT_EVENTS,events);
}
static void emit(InputKey key,InputType type,uint32_t sequence) {
    InputEvent event={.key=key,.type=type,.sequence=sequence};
    furi_pubsub_publish(events,&event);
}
bool h743_input_submit(InputKey key,InputType type) {
    if(!events || (unsigned)key>=InputKeyMAX || (unsigned)type>=InputTypeMAX) return false;
    if(type==InputTypePress) {
        if(sequences[key]) return false;
        released[key]=0;
        next_sequence=(next_sequence+1U)&0x3FFFFFFFU;
        if(!next_sequence) next_sequence=1;
        sequences[key]=(next_sequence<<2)|INPUT_SEQUENCE_SOURCE_SOFTWARE;
    } else if(type==InputTypeShort && !sequences[key] && released[key]) {
        emit(key,type,released[key]); released[key]=0; return true;
    } else if(!sequences[key]) return false;
    emit(key,type,sequences[key]);
    if(type==InputTypeRelease) {released[key]=sequences[key];sequences[key]=0;}
    return true;
}
void h743_input_reset(void) {
    if(!events) return;
    for(unsigned i=0;i<InputKeyMAX;i++) {
        released[i]=0;
        if(sequences[i]) {
            emit((InputKey)i,InputTypeRelease,sequences[i]);
            sequences[i]=0;
        }
    }
}
