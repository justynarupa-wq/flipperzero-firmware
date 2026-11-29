#include "rpc_transport.h"
#include "sd_read.h"
#include <assert.h>
#include <string.h>
#include <flipper.pb.h>
#include <pb_decode.h>
#include <pb_encode.h>

static unsigned position, closes;
FRESULT h743_sd_read_open(const char* path) {position=0; return path && strcmp(path,"/ext/test")==0?FR_OK:FR_NO_FILE;}
FRESULT h743_sd_read_next(void* data,unsigned cap,unsigned* bytes,bool* more) {
    unsigned n=900-position; if(n>cap)n=cap;
    for(unsigned i=0;i<n;i++) ((unsigned char*)data)[i]=(unsigned char)(position+i);
    position+=n;*bytes=n;*more=position<900;return FR_OK;
}
void h743_sd_read_close(void) {closes++;}
int main(void) {
    H743RpcTransport t={0};
    const char* start="start_rpc_session\r";
    assert(h743_rpc_transport_feed(&t,(const uint8_t*)start,strlen(start)));
    t.output_length=0;
    PB_Main req=PB_Main_init_zero;req.command_id=9;req.which_content=PB_Main_storage_read_request_tag;
    req.content.storage_read_request.path="/ext/test";
    uint8_t packet[128];pb_ostream_t writer=pb_ostream_from_buffer(packet,sizeof(packet));
    assert(pb_encode_ex(&writer,&PB_Main_msg,&req,PB_ENCODE_DELIMITED));
    assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    unsigned total=0;
    do {
        PB_Main response=PB_Main_init_zero;
        pb_istream_t reader=pb_istream_from_buffer(t.output,t.output_length);
        assert(pb_decode_ex(&reader,&PB_Main_msg,&response,PB_DECODE_DELIMITED));
        assert(response.command_id==9 && response.which_content==PB_Main_storage_read_response_tag);
        pb_bytes_array_t* data=response.content.storage_read_response.file.data;
        assert(data);
        for(unsigned i=0;i<data->size;i++) assert(data->bytes[i]==(unsigned char)(total+i));
        total+=data->size; assert(response.has_next==t.read_active);
        pb_release(&PB_Main_msg,&response);
        if(t.read_active) {t.output_length=0;assert(h743_rpc_transport_pump(&t));} else break;
    } while(1);
    assert(total==900);
    t.output_length=0; assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    assert(t.read_active);h743_rpc_transport_abort(&t);assert(closes==1 && !t.read_active);
    return 0;
}
