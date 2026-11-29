#include "rpc_core.h"
#include <assert.h>
#include <flipper.pb.h>
#include <pb_decode.h>
#include <pb_encode.h>
#include <string.h>
#ifdef H743_SD
#include "ff.h"
volatile uint32_t h743_sd_result, h743_sd_stage, h743_sd_hal_error;
volatile uint32_t h743_sd_boot_signature, h743_sd_partition_type, h743_sd_partition_lba;
bool h743_sd_space(uint64_t* total, uint64_t* free_space) {
    *total = 8000000000ULL; *free_space = 2000000000ULL; return true;
}
FRESULT h743_sd_stat(const char* path, uint32_t* size, bool* directory) {
    if(!path || strcmp(path,"/ext/test")!=0) return FR_NO_FILE;
    *size=123; *directory=false; return FR_OK;
}
#endif

static PB_Main exchange(PB_Main* request, bool* close) {
    uint8_t in[512], out[512];
    size_t out_size;
    pb_ostream_t writer = pb_ostream_from_buffer(in, sizeof(in));
    assert(pb_encode_ex(&writer, &PB_Main_msg, request, PB_ENCODE_DELIMITED));
    bool dfu;
    assert(h743_rpc_process(in, writer.bytes_written, out, sizeof(out), &out_size, close, &dfu));
    PB_Main response = PB_Main_init_zero;
    pb_istream_t reader = pb_istream_from_buffer(out, out_size);
    assert(pb_decode_ex(&reader, &PB_Main_msg, &response, PB_DECODE_DELIMITED));
    assert(response.command_id == request->command_id);
    return response;
}

int main(void) {
    bool close;
    PB_Main request = PB_Main_init_zero;
    request.command_id = 42;
    request.which_content = PB_Main_system_protobuf_version_request_tag;
    PB_Main response = exchange(&request, &close);
    assert(!close && response.which_content == PB_Main_system_protobuf_version_response_tag);
    assert(response.content.system_protobuf_version_response.minor == 25);
    pb_release(&PB_Main_msg, &response);
#ifdef H743_SD
    request.which_content = PB_Main_storage_info_request_tag;
    request.content.storage_info_request.path = "/ext";
    response = exchange(&request, &close);
    assert(response.which_content == PB_Main_storage_info_response_tag &&
           response.content.storage_info_response.total_space == 8000000000ULL &&
           response.content.storage_info_response.free_space == 2000000000ULL);
    pb_release(&PB_Main_msg, &response);
    request.content.storage_info_request.path = "/int";
    response = exchange(&request, &close);
    assert(response.command_status == PB_CommandStatus_ERROR_STORAGE_INVALID_PARAMETER);
    pb_release(&PB_Main_msg, &response);
    request.content.storage_info_request.path = NULL;
    request.which_content = PB_Main_storage_stat_request_tag;
    request.content.storage_stat_request.path = "/ext/test";
    response = exchange(&request, &close);
    assert(response.which_content == PB_Main_storage_stat_response_tag &&
           response.content.storage_stat_response.has_file &&
           response.content.storage_stat_response.file.size == 123);
    pb_release(&PB_Main_msg, &response);
    request.content.storage_stat_request.path = "/ext/missing";
    response = exchange(&request, &close);
    assert(response.command_status == PB_CommandStatus_ERROR_STORAGE_NOT_EXIST);
    pb_release(&PB_Main_msg, &response);
    request.content.storage_stat_request.path = NULL;
#endif
    request.which_content = PB_Main_system_ping_request_tag;
    response = exchange(&request, &close);
    assert(!close && response.which_content == PB_Main_system_ping_response_tag);
    pb_release(&PB_Main_msg, &response);
    PB_BYTES_ARRAY_T(3) ping_data = {3, {'a', 'b', 'c'}};
    request.content.system_ping_request.data = (pb_bytes_array_t*)&ping_data;
    response = exchange(&request, &close);
    assert(response.content.system_ping_response.data &&
           response.content.system_ping_response.data->size == 3 &&
           memcmp(response.content.system_ping_response.data->bytes, "abc", 3) == 0);
    pb_release(&PB_Main_msg, &response);
    request.content.system_ping_request.data = NULL;
    request.which_content = PB_Main_system_reboot_request_tag;
    response = exchange(&request, &close);
    assert(!close && response.command_status == PB_CommandStatus_ERROR_NOT_IMPLEMENTED);
    pb_release(&PB_Main_msg, &response);
    request.which_content = PB_Main_system_get_datetime_request_tag;
    response = exchange(&request, &close);
    assert(response.which_content == PB_Main_system_get_datetime_response_tag &&
           !response.content.system_get_datetime_response.has_datetime);
    pb_release(&PB_Main_msg, &response);
    request.which_content = PB_Main_stop_session_tag;
    response = exchange(&request, &close);
    assert(close && response.command_status == PB_CommandStatus_OK);
    pb_release(&PB_Main_msg, &response);
    request.which_content = PB_Main_property_get_request_tag;
    request.content.property_get_request.key = "devinfo";
    uint8_t encoded[128], replies[512]; size_t reply_size;
    pb_ostream_t writer = pb_ostream_from_buffer(encoded, sizeof(encoded));
    assert(pb_encode_ex(&writer, &PB_Main_msg, &request, PB_ENCODE_DELIMITED));
    bool dfu;
    assert(h743_rpc_process(encoded, writer.bytes_written, replies, sizeof(replies), &reply_size, &close, &dfu));
    pb_istream_t reader = pb_istream_from_buffer(replies, reply_size);
    for(unsigned i = 0; i < 3; ++i) {
        PB_Main item = PB_Main_init_zero;
        assert(pb_decode_ex(&reader, &PB_Main_msg, &item, PB_DECODE_DELIMITED));
        assert(item.which_content == PB_Main_property_get_response_tag && item.has_next == (i < 2));
        if(i == 0) assert(strcmp(item.content.property_get_response.value, "H743") == 0);
        pb_release(&PB_Main_msg, &item);
    }
    assert(reader.bytes_left == 0);
    uint8_t invalid[] = {0x80};
    uint8_t out[32];
    size_t size;
    assert(!h743_rpc_process(invalid, sizeof(invalid), out, sizeof(out), &size, &close, &dfu));
    return 0;
}
