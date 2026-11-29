#include "rpc_core.h"
#include "rpc_clock.h"
#include <flipper.pb.h>
#include <pb_decode.h>
#include <pb_encode.h>
#include <string.h>
#include <stdio.h>
#ifdef H743_SD
#include "ff.h"
extern bool h743_sd_space(uint64_t* total, uint64_t* free_space);
extern FRESULT h743_sd_stat(const char* path, uint32_t* size, bool* directory);
extern volatile uint32_t h743_sd_result, h743_sd_stage, h743_sd_hal_error;
extern volatile uint32_t h743_sd_boot_signature, h743_sd_partition_type, h743_sd_partition_lba;
#endif

bool h743_rpc_process(const uint8_t* input, size_t input_size, uint8_t* output,
                      size_t output_capacity, size_t* output_size, bool* close_session,
                      bool* enter_dfu) {
    PB_Main request = PB_Main_init_zero;
    PB_Main response = PB_Main_init_zero;
    pb_istream_t in = pb_istream_from_buffer(input, input_size);
    *output_size = 0;
    *close_session = false;
    *enter_dfu = false;
    if(!pb_decode_ex(&in, &PB_Main_msg, &request, PB_DECODE_DELIMITED) ||
       in.bytes_left != 0 || !request.which_content) {
        pb_release(&PB_Main_msg, &request);
        return false;
    }
    response.command_id = request.command_id;
    response.which_content = PB_Main_empty_tag;
#ifdef H743_SD
    if(!request.has_next && request.which_content == PB_Main_property_get_request_tag &&
       request.content.property_get_request.key &&
       strcmp(request.content.property_get_request.key, "h743.storage.status") == 0) {
        char status[96];
        snprintf(status, sizeof(status), "%lu,%lu,%lu,%lu,%lu,%lu", (unsigned long)h743_sd_result,
                 (unsigned long)h743_sd_stage, (unsigned long)h743_sd_hal_error,
                 (unsigned long)h743_sd_boot_signature, (unsigned long)h743_sd_partition_type,
                 (unsigned long)h743_sd_partition_lba);
        response.which_content = PB_Main_property_get_response_tag;
        response.content.property_get_response.key = "h743.storage.status";
        response.content.property_get_response.value = status;
        pb_ostream_t out = pb_ostream_from_buffer(output, output_capacity);
        bool ok = pb_encode_ex(&out, &PB_Main_msg, &response, PB_ENCODE_DELIMITED);
        if(ok) *output_size = out.bytes_written;
        pb_release(&PB_Main_msg, &request);
        return ok;
    }
#endif
    if(!request.has_next && request.which_content == PB_Main_property_get_request_tag &&
       request.content.property_get_request.key &&
       strcmp(request.content.property_get_request.key, "devinfo") == 0) {
        static const struct { const char* key; const char* value; } info[] = {
            {"hardware.name", "H743"},
            {"hardware.target", "743"},
            {"firmware.version", "H743 experimental"},
        };
        pb_ostream_t out = pb_ostream_from_buffer(output, output_capacity);
        response.which_content = PB_Main_property_get_response_tag;
        bool ok = true;
        for(size_t i = 0; i < sizeof(info) / sizeof(info[0]); ++i) {
            response.has_next = i + 1 < sizeof(info) / sizeof(info[0]);
            response.content.property_get_response.key = (char*)info[i].key;
            response.content.property_get_response.value = (char*)info[i].value;
            if(!pb_encode_ex(&out, &PB_Main_msg, &response, PB_ENCODE_DELIMITED)) {
                ok = false;
                break;
            }
        }
        if(ok) *output_size = out.bytes_written;
        pb_release(&PB_Main_msg, &request);
        return ok;
    }
    if(request.has_next) {
        response.command_status = PB_CommandStatus_ERROR_INVALID_PARAMETERS;
    } else if(request.which_content == PB_Main_system_protobuf_version_request_tag) {
        response.which_content = PB_Main_system_protobuf_version_response_tag;
        response.content.system_protobuf_version_response.major = 0;
        response.content.system_protobuf_version_response.minor = 25;
    } else if(request.which_content == PB_Main_system_ping_request_tag) {
        response.which_content = PB_Main_system_ping_response_tag;
        response.content.system_ping_response.data = request.content.system_ping_request.data;
    } else if(request.which_content == PB_Main_storage_info_request_tag) {
        response.command_status = PB_CommandStatus_ERROR_STORAGE_NOT_READY;
#ifdef H743_SD
        const char* path = request.content.storage_info_request.path;
        if(path && (strcmp(path, "/ext") == 0 || strcmp(path, "/ext/") == 0)) {
            uint64_t total, free_space;
            if(h743_sd_space(&total, &free_space)) {
                response.command_status = PB_CommandStatus_OK;
                response.which_content = PB_Main_storage_info_response_tag;
                response.content.storage_info_response.total_space = total;
                response.content.storage_info_response.free_space = free_space;
            }
        } else {
            response.command_status = PB_CommandStatus_ERROR_STORAGE_INVALID_PARAMETER;
        }
#endif
    } else if(request.which_content == PB_Main_storage_stat_request_tag) {
        response.command_status = PB_CommandStatus_ERROR_STORAGE_NOT_READY;
#ifdef H743_SD
        uint32_t size=0; bool directory=false;
        FRESULT result=h743_sd_stat(request.content.storage_stat_request.path,&size,&directory);
        if(result==FR_OK) {
            response.command_status=PB_CommandStatus_OK;
            response.which_content=PB_Main_storage_stat_response_tag;
            response.content.storage_stat_response.has_file=true;
            response.content.storage_stat_response.file.type=directory ? PB_Storage_File_FileType_DIR : PB_Storage_File_FileType_FILE;
            response.content.storage_stat_response.file.size=size;
        } else if(result==FR_NO_FILE || result==FR_NO_PATH) {
            response.command_status=PB_CommandStatus_ERROR_STORAGE_NOT_EXIST;
        } else if(result==FR_INVALID_NAME || result==FR_INVALID_PARAMETER) {
            response.command_status=PB_CommandStatus_ERROR_STORAGE_INVALID_PARAMETER;
        }
#endif
    } else if(request.which_content == PB_Main_system_get_datetime_request_tag) {
        response.which_content = PB_Main_system_get_datetime_response_tag;
        response.content.system_get_datetime_response.has_datetime =
            h743_rpc_clock_read(&response.content.system_get_datetime_response.datetime);
    } else if(request.which_content == PB_Main_system_set_datetime_request_tag) {
        if(!request.content.system_set_datetime_request.has_datetime ||
           !h743_rpc_clock_write(&request.content.system_set_datetime_request.datetime))
            response.command_status = PB_CommandStatus_ERROR_INVALID_PARAMETERS;
    } else if(request.which_content == PB_Main_stop_session_tag) {
        *close_session = true;
    } else if(request.which_content == PB_Main_system_reboot_request_tag &&
              request.content.system_reboot_request.mode == PB_System_RebootRequest_RebootMode_DFU) {
        *enter_dfu = true;
    } else {
        response.command_status = PB_CommandStatus_ERROR_NOT_IMPLEMENTED;
    }
    pb_ostream_t out = pb_ostream_from_buffer(output, output_capacity);
    bool ok = pb_encode_ex(&out, &PB_Main_msg, &response, PB_ENCODE_DELIMITED);
    if(ok) *output_size = out.bytes_written;
    else {*close_session = false; *enter_dfu = false;}
    pb_release(&PB_Main_msg, &request);
    return ok;
}
