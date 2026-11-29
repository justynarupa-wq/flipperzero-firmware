#include "rpc_transport.h"
#include "sd_read.h"
#include "sd_list.h"
#include <assert.h>
#include <string.h>
#include <flipper.pb.h>
#include <pb_decode.h>
#include <pb_encode.h>

static unsigned position, closes;
static unsigned list_position, list_closes;
FRESULT h743_sd_list_open(const char* path,uint32_t max_size) {
    (void)max_size; list_position=0;return path && strcmp(path,"/ext")==0?FR_OK:FR_NO_PATH;
}
FRESULT h743_sd_list_next(char* name,unsigned capacity,uint32_t* size,bool* directory,bool* present,bool* more) {
    (void)capacity;strcpy(name,list_position==0?"A.TXT":"B.TXT");
    *size=10+list_position;*directory=false;*present=true;*more=++list_position<2;return FR_OK;
}
void h743_sd_list_close(void) {list_closes++;}
FRESULT h743_sd_list_file_open(const char* name) {
    position=0;return name && (strcmp(name,"A.TXT")==0 || strcmp(name,"B.TXT")==0)?FR_OK:FR_NO_FILE;
}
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
    assert(h743_rpc_transport_feed(&t,(const uint8_t*)start,strlen(start)));t.output_length=0;
    req= (PB_Main)PB_Main_init_zero;req.command_id=10;req.which_content=PB_Main_storage_list_request_tag;
    req.content.storage_list_request.path="/ext";
    writer=pb_ostream_from_buffer(packet,sizeof(packet));
    assert(pb_encode_ex(&writer,&PB_Main_msg,&req,PB_ENCODE_DELIMITED));
    assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    for(unsigned i=0;i<2;i++) {
        PB_Main response=PB_Main_init_zero;
        pb_istream_t reader=pb_istream_from_buffer(t.output,t.output_length);
        assert(pb_decode_ex(&reader,&PB_Main_msg,&response,PB_DECODE_DELIMITED));
        assert(response.command_id==10 && response.which_content==PB_Main_storage_list_response_tag);
        assert(response.content.storage_list_response.file_count==1 && response.has_next==(i==0));
        assert(strcmp(response.content.storage_list_response.file[0].name,i==0?"A.TXT":"B.TXT")==0);
        pb_release(&PB_Main_msg,&response);
        if(t.list_active) {t.output_length=0;assert(h743_rpc_transport_pump(&t));}
    }
    t.output_length=0;assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    assert(t.list_active);h743_rpc_transport_abort(&t);assert(list_closes==2);
    assert(h743_rpc_transport_feed(&t,(const uint8_t*)start,strlen(start)));t.output_length=0;
    req=(PB_Main)PB_Main_init_zero;req.command_id=11;req.which_content=PB_Main_storage_md5sum_request_tag;
    req.content.storage_md5sum_request.path="/ext/test";
    writer=pb_ostream_from_buffer(packet,sizeof(packet));
    assert(pb_encode_ex(&writer,&PB_Main_msg,&req,PB_ENCODE_DELIMITED));
    assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    assert(t.md5_active);
    while(t.md5_active) assert(h743_rpc_transport_pump(&t));
    PB_Main hash=PB_Main_init_zero;
    pb_istream_t reader=pb_istream_from_buffer(t.output,t.output_length);
    assert(pb_decode_ex(&reader,&PB_Main_msg,&hash,PB_DECODE_DELIMITED));
    assert(hash.command_id==11 && hash.which_content==PB_Main_storage_md5sum_response_tag);
    assert(strcmp(hash.content.storage_md5sum_response.md5sum,"2001a8e7f4245f2250efa10dac18665f")==0);
    pb_release(&PB_Main_msg,&hash);
    t.output_length=0;assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    assert(t.md5_active);h743_rpc_transport_abort(&t);assert(closes==2);
    assert(h743_rpc_transport_feed(&t,(const uint8_t*)start,strlen(start)));t.output_length=0;
    req=(PB_Main)PB_Main_init_zero;req.command_id=12;req.which_content=PB_Main_storage_list_request_tag;
    req.content.storage_list_request.path="/ext";req.content.storage_list_request.include_md5=true;
    writer=pb_ostream_from_buffer(packet,sizeof(packet));
    assert(pb_encode_ex(&writer,&PB_Main_msg,&req,PB_ENCODE_DELIMITED));
    assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    for(unsigned i=0;i<2;i++) {
        while(!t.output_length) assert(h743_rpc_transport_pump(&t));
        PB_Main item=PB_Main_init_zero;
        reader=pb_istream_from_buffer(t.output,t.output_length);
        assert(pb_decode_ex(&reader,&PB_Main_msg,&item,PB_DECODE_DELIMITED));
        assert(item.command_id==12 && item.which_content==PB_Main_storage_list_response_tag);
        assert(item.content.storage_list_response.file_count==1 && item.has_next==(i==0));
        assert(strcmp(item.content.storage_list_response.file[0].name,i==0?"A.TXT":"B.TXT")==0);
        assert(strcmp(item.content.storage_list_response.file[0].md5sum,"2001a8e7f4245f2250efa10dac18665f")==0);
        pb_release(&PB_Main_msg,&item);t.output_length=0;
        if(t.list_active) assert(h743_rpc_transport_pump(&t));
    }
    assert(!t.list_active && list_closes==3);
    assert(h743_rpc_transport_feed(&t,packet,writer.bytes_written));
    assert(t.list_hash_active);h743_rpc_transport_abort(&t);assert(list_closes==4);
    return 0;
}
