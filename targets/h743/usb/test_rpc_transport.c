#include "rpc_transport.h"
#include <assert.h>
#include <string.h>
#include <flipper.pb.h>
#include <pb_decode.h>
#include <pb_encode.h>

int main(void) {
    H743RpcTransport t;
    h743_rpc_transport_reset(&t);
    const char* command = "start_rpc_session\r";
    for(size_t i = 0; i < strlen(command); ++i)
        assert(h743_rpc_transport_feed(&t, (const uint8_t*)command + i, 1));
    assert(t.active && t.output_length == strlen("start_rpc_session\r\n"));
    t.output_length = 0;
    PB_Main request = PB_Main_init_zero;
    request.command_id = 123;
    request.which_content = PB_Main_system_protobuf_version_request_tag;
    uint8_t buffer[512];
    pb_ostream_t out = pb_ostream_from_buffer(buffer, sizeof(buffer));
    assert(pb_encode_ex(&out, &PB_Main_msg, &request, PB_ENCODE_DELIMITED));
    for(size_t i = 0; i < out.bytes_written; ++i)
        assert(h743_rpc_transport_feed(&t, buffer + i, 1));
    PB_Main response = PB_Main_init_zero;
    pb_istream_t in = pb_istream_from_buffer(t.output, t.output_length);
    assert(pb_decode_ex(&in, &PB_Main_msg, &response, PB_DECODE_DELIMITED));
    assert(response.command_id == 123 && response.which_content == PB_Main_system_protobuf_version_response_tag);
    pb_release(&PB_Main_msg, &response);
    t.output_length = 0;
    request.which_content = PB_Main_system_reboot_request_tag;
    request.content.system_reboot_request.mode = PB_System_RebootRequest_RebootMode_DFU;
    out = pb_ostream_from_buffer(buffer, sizeof(buffer));
    assert(pb_encode_ex(&out, &PB_Main_msg, &request, PB_ENCODE_DELIMITED));
    assert(h743_rpc_transport_feed(&t, buffer, out.bytes_written));
    assert(t.dfu_requested && t.output_length > 0);
    h743_rpc_transport_reset(&t);
    assert(!t.active && !t.output_length);
    assert(h743_rpc_transport_feed(&t, (const uint8_t*)command, strlen(command)));
    const uint8_t oversized[] = {0xff, 0xff, 0xff, 0xff, 0x7f};
    assert(!h743_rpc_transport_feed(&t, oversized, sizeof(oversized)));
    h743_rpc_transport_reset(&t);
    const char* dfu = "h743_enter_dfu\r";
    for(size_t i = 0; i < strlen(dfu); ++i)
        assert(h743_rpc_transport_feed(&t, (const uint8_t*)dfu + i, 1));
    assert(t.dfu_requested && !t.active);
    assert(t.output_length == strlen("Entering DFU\r\n"));
    h743_rpc_transport_reset(&t);
    assert(!t.dfu_requested);
    uint32_t random = 0x12345678U;
    for(unsigned run = 0; run < 1000; ++run) {
        uint8_t noise[64];
        h743_rpc_transport_reset(&t);
        assert(h743_rpc_transport_feed(&t, (const uint8_t*)command, strlen(command)));
        for(size_t i = 0; i < sizeof(noise); ++i) {
            random ^= random << 13; random ^= random >> 17; random ^= random << 5;
            noise[i] = (uint8_t)random;
        }
        (void)h743_rpc_transport_feed(&t, noise, sizeof(noise));
    }
    return 0;
}
