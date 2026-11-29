#include "rpc_transport.h"
#include "rpc_core.h"
#include <string.h>

void h743_rpc_transport_reset(H743RpcTransport* transport) {
    memset(transport, 0, sizeof(*transport));
}

static bool append(H743RpcTransport* t, const void* bytes, size_t length) {
    if(length > sizeof(t->output) - t->output_length) return false;
    memcpy(t->output + t->output_length, bytes, length);
    t->output_length += length;
    return true;
}

bool h743_rpc_transport_feed(H743RpcTransport* t, const uint8_t* data, size_t size) {
    static const char acknowledgement[] = "start_rpc_session\r\n";
    for(size_t i = 0; i < size; ++i) {
        uint8_t byte = data[i];
        if(!t->active) {
            static const char dfu_command[] = "h743_enter_dfu";
            if((byte=='\r' || byte=='\n') && !t->start.discard &&
               t->start.length==sizeof(dfu_command)-1 &&
               memcmp(t->start.command,dfu_command,sizeof(dfu_command)-1)==0) {
                static const char notice[]="Entering DFU\r\n";
                if(!append(t,notice,sizeof(notice)-1)) return false;
                t->dfu_requested=true;
                h743_rpc_start_reset(&t->start);
                return true;
            }
            if(h743_rpc_start_feed(&t->start, byte)) {
                if(!append(t, acknowledgement, sizeof(acknowledgement) - 1)) return false;
                t->active = true;
            }
            continue;
        }
        if(t->frame_length == sizeof(t->frame)) return false;
        t->frame[t->frame_length++] = byte;
        if(!t->prefix_length || (t->frame[t->prefix_length - 1] & 0x80)) {
            if(t->prefix_length == 5 || (t->prefix_length == 4 && (byte & 0xf0))) return false;
            t->expected |= (uint32_t)(byte & 0x7f) << (7 * t->prefix_length++);
            if(byte & 0x80) continue;
            if(!t->expected || t->expected > sizeof(t->frame) - t->prefix_length) return false;
        }
        if(t->frame_length == t->prefix_length + t->expected) {
            uint8_t response[512]; size_t length = 0; bool close = false, dfu = false;
            if(!h743_rpc_process(t->frame, t->frame_length, response, sizeof(response), &length, &close, &dfu) ||
               !append(t, response, length)) return false;
            t->expected = 0; t->prefix_length = 0; t->frame_length = 0;
            if(dfu) {t->dfu_requested=true; return true;}
            if(close) {
                t->active = false;
                h743_rpc_start_reset(&t->start);
            }
        }
    }
    return true;
}
