#include "gpt.h"
#include <assert.h>
#include <string.h>
static uint8_t disk[3][512];
static void put32(uint8_t* p,uint32_t x) {for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(x>>(8*i));}
static uint32_t crc(const uint8_t* p,unsigned n) {
    uint32_t c=~0U; while(n--) {c^=*p++;for(unsigned i=0;i<8;i++) c=(c>>1)^(0xedb88320U & (0U-(c&1U)));}return c^~0U;
}
static bool read_sector(uint32_t lba,uint8_t* out,void* ctx) {
    (void)ctx; if(lba>=3) return false;memcpy(out,disk[lba],512);return true;
}
static void header_crc(void) {put32(disk[1]+16,0);put32(disk[1]+16,crc(disk[1],92));}
int main(void) {
    static const uint8_t basic[16]={0xa2,0xa0,0xd0,0xeb,0xe5,0xb9,0x33,0x44,0x87,0xc0,0x68,0xb6,0xb7,0x26,0x99,0xc7};
    memcpy(disk[1],"EFI PART",8);put32(disk[1]+12,92);put32(disk[1]+24,1);
    put32(disk[1]+32,999);put32(disk[1]+40,34);put32(disk[1]+48,966);
    put32(disk[1]+72,2);put32(disk[1]+80,4);put32(disk[1]+84,128);
    memcpy(disk[2],basic,16);put32(disk[2]+32,40);put32(disk[2]+40,800);
    put32(disk[1]+88,crc(disk[2],512));header_crc();
    uint32_t start=0,length=0;
    assert(h743_gpt_partition(read_sector,0,1000,&start,&length));
    assert(start==40 && length==761);
    disk[2][70]^=1;assert(!h743_gpt_partition(read_sector,0,1000,&start,&length));disk[2][70]^=1;
    put32(disk[2]+40,999);put32(disk[1]+88,crc(disk[2],512));header_crc();
    assert(!h743_gpt_partition(read_sector,0,1000,&start,&length));
    disk[1][24]^=1;assert(!h743_gpt_partition(read_sector,0,1000,&start,&length));
    return 0;
}
