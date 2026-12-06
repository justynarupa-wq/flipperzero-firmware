/* Single task owns virtual input. No RF, GPIO or privileged actions. */
#include "virtual_input.h"
#include "virtual_input_state.h"
#include <furi.h>
static FuriPubSub* events;
static H743VirtualInputState input_state;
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
    uint32_t sequence;
    if(!h743_virtual_input_state_submit(&input_state,key,type,&sequence)) return false;
    emit(key,type,sequence);
    return true;
}

const char* input_get_key_name(InputKey key) {
    static const char* const names[InputKeyMAX]={"Up","Down","Right","Left","OK","Back"};
    return (unsigned)key<InputKeyMAX?names[key]:"Unknown";
}

const char* input_get_type_name(InputType type) {
    static const char* const names[InputTypeMAX]={"Press","Release","Short","Long","Repeat"};
    return (unsigned)type<InputTypeMAX?names[type]:"Unknown";
}

void h743_input_reset(void) {
    if(!events) return;
    for(unsigned i=0;i<InputKeyMAX;i++) {
        uint32_t sequence;
        if(h743_virtual_input_state_release(&input_state,i,&sequence))
            emit((InputKey)i,InputTypeRelease,sequence);
    }
}
