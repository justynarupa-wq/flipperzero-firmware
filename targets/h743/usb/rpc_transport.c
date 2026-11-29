#include "rpc_transport.h"
#include "rpc_core.h"
#include <string.h>
#ifdef H743_SD
#include "sd_read.h"
#include "sd_list.h"
#include <flipper.pb.h>
#include <pb_decode.h>
#include <pb_encode.h>
#endif

void h743_rpc_transport_reset(H743RpcTransport* transport) {
    memset(transport, 0, sizeof(*transport));
}
void h743_rpc_transport_abort(H743RpcTransport* t) {
#ifdef H743_SD
    if(t->read_active) h743_sd_read_close();
    if(t->list_active) h743_sd_list_close();
    if(t->list_hash_active) mbedtls_md5_free(&t->md5);
    if(t->md5_active) {h743_sd_read_close(); mbedtls_md5_free(&t->md5);}
#endif
    h743_rpc_transport_reset(t);
}
bool h743_rpc_transport_pump(H743RpcTransport* t) {
#ifdef H743_SD
    if(t->md5_active) {
        uint8_t bytes[512], digest[16]; unsigned received=0; bool more=false;
        FRESULT result=h743_sd_read_next(bytes,sizeof(bytes),&received,&more);
        if(result==FR_OK && mbedtls_md5_update(&t->md5,bytes,received)!=0) result=FR_INT_ERR;
        if(result==FR_OK && more) return true;
        PB_Main response=PB_Main_init_zero;
        response.command_id=t->md5_command;
        if(result==FR_OK && mbedtls_md5_finish(&t->md5,digest)==0) {
            static const char hex[]="0123456789abcdef";
            response.which_content=PB_Main_storage_md5sum_response_tag;
            for(unsigned i=0;i<16;i++) {
                response.content.storage_md5sum_response.md5sum[2*i]=hex[digest[i]>>4];
                response.content.storage_md5sum_response.md5sum[2*i+1]=hex[digest[i]&15];
            }
        } else {
            h743_sd_read_close();
            response.which_content=PB_Main_empty_tag;
            response.command_status=PB_CommandStatus_ERROR_STORAGE_INTERNAL;
        }
        mbedtls_md5_free(&t->md5);t->md5_active=false;
        pb_ostream_t out=pb_ostream_from_buffer(t->output,sizeof(t->output));
        if(!pb_encode_ex(&out,&PB_Main_msg,&response,PB_ENCODE_DELIMITED)) return false;
        t->output_length=out.bytes_written;
    } else if(t->read_active) {
        PB_BYTES_ARRAY_T(384) data; unsigned received=0; bool more=false;
        FRESULT result=h743_sd_read_next(data.bytes,sizeof(data.bytes),&received,&more);
        PB_Main response=PB_Main_init_zero;
        response.command_id=t->read_command;
        response.which_content=result==FR_OK?PB_Main_storage_read_response_tag:PB_Main_empty_tag;
        response.command_status=result==FR_OK?PB_CommandStatus_OK:PB_CommandStatus_ERROR_STORAGE_INTERNAL;
        response.has_next=result==FR_OK && more;
        if(result==FR_OK) {
            data.size=(pb_size_t)received;
            response.content.storage_read_response.has_file=true;
            response.content.storage_read_response.file.data=(pb_bytes_array_t*)&data;
        }
        pb_ostream_t out=pb_ostream_from_buffer(t->output,sizeof(t->output));
        if(!pb_encode_ex(&out,&PB_Main_msg,&response,PB_ENCODE_DELIMITED)) {
            h743_rpc_transport_abort(t); return false;
        }
        t->output_length=out.bytes_written;
        t->read_active=more && result==FR_OK;
    } else if(t->list_active) {
        FRESULT result=FR_OK; bool present=t->list_entry_pending;
        if(t->list_hash_active) {
            uint8_t bytes[512],digest[16]; unsigned received=0; bool more=false;
            result=h743_sd_read_next(bytes,sizeof(bytes),&received,&more);
            if(result==FR_OK && mbedtls_md5_update(&t->md5,bytes,received)!=0) result=FR_INT_ERR;
            if(result==FR_OK && more) return true;
            if(result==FR_OK && mbedtls_md5_finish(&t->md5,digest)==0) {
                static const char hex[]="0123456789abcdef";
                for(unsigned i=0;i<16;i++) {
                    t->list_digest[2*i]=hex[digest[i]>>4];
                    t->list_digest[2*i+1]=hex[digest[i]&15];
                }
                t->list_digest[32]='\0';
            } else h743_sd_read_close();
            mbedtls_md5_free(&t->md5);t->list_hash_active=false;
            /* Upstream lists the entry even when its digest cannot be read. */
            result=FR_OK;
        } else if(!present) {
            result=h743_sd_list_next(t->list_name,sizeof(t->list_name),&t->list_size,
                                     &t->list_directory,&present,&t->list_more);
            t->list_entry_pending=present;
            t->list_digest[0]='\0';
            if(result==FR_OK && present && t->list_include_md5 && !t->list_directory &&
               h743_sd_list_file_open(t->list_name)==FR_OK) {
                mbedtls_md5_init(&t->md5);
                if(mbedtls_md5_starts(&t->md5)==0) {t->list_hash_active=true;return true;}
                mbedtls_md5_free(&t->md5);h743_sd_read_close();
            }
        }
        PB_Main response=PB_Main_init_zero;
        response.command_id=t->list_command;
        response.which_content=result==FR_OK?PB_Main_storage_list_response_tag:PB_Main_empty_tag;
        response.command_status=result==FR_OK?PB_CommandStatus_OK:PB_CommandStatus_ERROR_STORAGE_INTERNAL;
        response.has_next=result==FR_OK && t->list_more;
        if(result==FR_OK && present) {
            response.content.storage_list_response.file_count=1;
            response.content.storage_list_response.file[0].name=t->list_name;
            response.content.storage_list_response.file[0].size=t->list_size;
            response.content.storage_list_response.file[0].type=t->list_directory?PB_Storage_File_FileType_DIR:PB_Storage_File_FileType_FILE;
            memcpy(response.content.storage_list_response.file[0].md5sum,t->list_digest,sizeof(t->list_digest));
        }
        pb_ostream_t out=pb_ostream_from_buffer(t->output,sizeof(t->output));
        if(!pb_encode_ex(&out,&PB_Main_msg,&response,PB_ENCODE_DELIMITED)) {
            h743_rpc_transport_abort(t);return false;
        }
        t->output_length=out.bytes_written;t->list_entry_pending=false;
        t->list_active=t->list_more && result==FR_OK;
        if(!t->list_active) h743_sd_list_close();
    }
#else
    (void)t;
#endif
    return true;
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
#ifdef H743_SD
            PB_Main request=PB_Main_init_zero;
            pb_istream_t in=pb_istream_from_buffer(t->frame,t->frame_length);
            if(!pb_decode_ex(&in,&PB_Main_msg,&request,PB_DECODE_DELIMITED)) {
                pb_release(&PB_Main_msg,&request); return false;
            }
            if(request.which_content==PB_Main_storage_md5sum_request_tag && !request.has_next) {
                FRESULT result=h743_sd_read_open(request.content.storage_md5sum_request.path);
                t->md5_command=request.command_id;
                pb_release(&PB_Main_msg,&request);
                t->expected=0;t->prefix_length=0;t->frame_length=0;
                if(result==FR_OK) {
                    mbedtls_md5_init(&t->md5);
                    t->md5_active=true;
                    if(mbedtls_md5_starts(&t->md5)!=0 || i+1!=size || t->output_length) {
                        h743_rpc_transport_abort(t);return false;
                    }
                } else {
                    PB_Main error=PB_Main_init_zero;
                    error.command_id=t->md5_command;error.which_content=PB_Main_empty_tag;
                    error.command_status=(result==FR_NO_FILE || result==FR_NO_PATH)?PB_CommandStatus_ERROR_STORAGE_NOT_EXIST:
                        (result==FR_INVALID_NAME)?PB_CommandStatus_ERROR_STORAGE_INVALID_PARAMETER:PB_CommandStatus_ERROR_STORAGE_NOT_READY;
                    uint8_t bytes[64];pb_ostream_t out=pb_ostream_from_buffer(bytes,sizeof(bytes));
                    if(!pb_encode_ex(&out,&PB_Main_msg,&error,PB_ENCODE_DELIMITED) || !append(t,bytes,out.bytes_written)) return false;
                }
                continue;
            }
            if(request.which_content==PB_Main_storage_read_request_tag && !request.has_next) {
                FRESULT result=h743_sd_read_open(request.content.storage_read_request.path);
                t->read_command=request.command_id;
                pb_release(&PB_Main_msg,&request);
                t->expected=0; t->prefix_length=0; t->frame_length=0;
                if(result==FR_OK) {
                    t->read_active=true;
                    if(i+1!=size || t->output_length || !h743_rpc_transport_pump(t)) {
                        h743_rpc_transport_abort(t); return false;
                    }
                } else {
                    PB_Main error=PB_Main_init_zero;
                    error.command_id=t->read_command;error.which_content=PB_Main_empty_tag;
                    error.command_status=(result==FR_NO_FILE || result==FR_NO_PATH)?PB_CommandStatus_ERROR_STORAGE_NOT_EXIST:
                        (result==FR_INVALID_NAME)?PB_CommandStatus_ERROR_STORAGE_INVALID_PARAMETER:PB_CommandStatus_ERROR_STORAGE_NOT_READY;
                    uint8_t bytes[64]; pb_ostream_t out=pb_ostream_from_buffer(bytes,sizeof(bytes));
                    if(!pb_encode_ex(&out,&PB_Main_msg,&error,PB_ENCODE_DELIMITED) || !append(t,bytes,out.bytes_written)) return false;
                }
                continue;
            }
            if(request.which_content==PB_Main_storage_list_request_tag && !request.has_next) {
                bool md5=request.content.storage_list_request.include_md5;
                if(request.content.storage_list_request.path && strcmp(request.content.storage_list_request.path,"/")==0) {
                    PB_Main root=PB_Main_init_zero;
                    root.command_id=request.command_id;root.which_content=PB_Main_storage_list_response_tag;
                    root.content.storage_list_response.file_count=1;
                    root.content.storage_list_response.file[0].name="ext";
                    root.content.storage_list_response.file[0].type=PB_Storage_File_FileType_DIR;
                    uint8_t bytes[64];pb_ostream_t out=pb_ostream_from_buffer(bytes,sizeof(bytes));
                    bool ok=pb_encode_ex(&out,&PB_Main_msg,&root,PB_ENCODE_DELIMITED) && append(t,bytes,out.bytes_written);
                    pb_release(&PB_Main_msg,&request);
                    t->expected=0;t->prefix_length=0;t->frame_length=0;
                    if(!ok) return false;
                    continue;
                }
                FRESULT result=h743_sd_list_open(request.content.storage_list_request.path,
                    request.content.storage_list_request.filter_max_size);
                t->list_command=request.command_id;
                t->list_include_md5=md5;t->list_entry_pending=false;t->list_more=false;
                pb_release(&PB_Main_msg,&request);
                t->expected=0;t->prefix_length=0;t->frame_length=0;
                if(result==FR_OK) {
                    t->list_active=true;
                    if(i+1!=size || t->output_length || !h743_rpc_transport_pump(t)) {
                        h743_rpc_transport_abort(t);return false;
                    }
                } else {
                    PB_Main error=PB_Main_init_zero;
                    error.command_id=t->list_command;error.which_content=PB_Main_empty_tag;
                    error.command_status=(result==FR_NO_FILE || result==FR_NO_PATH)?PB_CommandStatus_ERROR_STORAGE_NOT_EXIST:
                        (result==FR_INVALID_NAME)?PB_CommandStatus_ERROR_STORAGE_INVALID_PARAMETER:PB_CommandStatus_ERROR_STORAGE_NOT_READY;
                    uint8_t bytes[64];pb_ostream_t out=pb_ostream_from_buffer(bytes,sizeof(bytes));
                    if(!pb_encode_ex(&out,&PB_Main_msg,&error,PB_ENCODE_DELIMITED) || !append(t,bytes,out.bytes_written)) return false;
                }
                continue;
            }
            pb_release(&PB_Main_msg,&request);
#endif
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
