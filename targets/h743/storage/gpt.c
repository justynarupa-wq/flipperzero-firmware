#include "gpt.h"
#include <string.h>
static uint32_t u32(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static uint64_t u64(const uint8_t* p) {return (uint64_t)u32(p) | (uint64_t)u32(p+4)<<32;}
static uint32_t crc(uint32_t c, const uint8_t* p, uint32_t n) {
    while(n--) {c^=*p++; for(unsigned i=0;i<8;i++) c=(c>>1) ^ (0xedb88320U & (0U-(c&1U)));}
    return c;
}
bool h743_gpt_partition(H743SectorRead read_sector, void* context, uint32_t sectors,
                        uint32_t* start, uint32_t* length) {
    static const uint8_t basic[16]={0xa2,0xa0,0xd0,0xeb,0xe5,0xb9,0x33,0x44,0x87,0xc0,0x68,0xb6,0xb7,0x26,0x99,0xc7};
    uint8_t b[512];
    if(!read_sector || !start || !length || sectors<3 || !read_sector(1,b,context) ||
       memcmp(b,"EFI PART",8)!=0) return false;
    uint32_t header_size=u32(b+12), expected_header_crc=u32(b+16);
    if(header_size<92 || header_size>512 || u64(b+24)!=1 || u64(b+32)>=sectors) return false;
    memset(b+16,0,4);
    if((crc(~0U,b,header_size)^~0U)!=expected_header_crc) return false;
    uint64_t first_usable=u64(b+40), last_usable=u64(b+48), table=u64(b+72);
    uint32_t count=u32(b+80), entry_size=u32(b+84), expected_crc=u32(b+88);
    if(first_usable>last_usable || last_usable>=sectors || table<2 || table>=sectors ||
       !count || count>128 || entry_size!=128 || table+((uint64_t)count*128+511)/512>sectors) return false;
    uint32_t c=~0U, chosen_start=0, chosen_length=0;
    for(uint32_t i=0;i<count;i++) {
        if(i%4==0 && !read_sector((uint32_t)table+i/4,b,context)) return false;
        const uint8_t* e=b+(i%4)*128;
        c=crc(c,e,128);
        if(!chosen_length && memcmp(e,basic,16)==0) {
            uint64_t first=u64(e+32), last=u64(e+40);
            if(first<first_usable || last>last_usable || first>last || last-first+1>UINT32_MAX) return false;
            chosen_start=(uint32_t)first; chosen_length=(uint32_t)(last-first+1);
        }
    }
    if((c^~0U)!=expected_crc || !chosen_length) return false;
    *start=chosen_start; *length=chosen_length; return true;
}
