#include "app_common.h"
#include "app_overlay.h"
#include "app_overlay_crc.h"
#include "app_overlay_cache.h"
#define prefix_guard (*(unsigned char*)(APP_OVERLAY_BASE-APP_OVERLAY_CACHE_SCRATCH_BYTES-1))
#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifdef OVERLAY_Z80_TEST
volatile unsigned int overlay_test_failure;
volatile unsigned char overlay_test_finished;
void overlay_test_stop(void) { for(;;) {} }
#undef assert
#define assert(test) do { if(!(test)) { overlay_test_failure=__LINE__; overlay_test_finished=1; overlay_test_stop(); } } while(0)
#endif

enum { VALID, SHORT_HEADER, SHORT_PAYLOAD, READ_ERROR, BAD_CRC, EXTRA_BYTE,
       OLD_VERSION, WRONG_CPU, WRONG_ROLE, BAD_BSS, LOW_ENTRY, WRONG_TUPLE };
static unsigned char file_header[20],fault,opened,closed;
static unsigned int length,position,payload_reads,captures,last_payload_capture;
static unsigned char pattern(unsigned int at) { return (unsigned char)(at^(at>>8)^0x5A); }
static void word(unsigned char at,unsigned int value) {
    file_header[at]=(unsigned char)value; file_header[at+1]=(unsigned char)(value>>8);
}
static fat_status_t open_file(const char* path,unsigned char* handle) {
    assert(!strcmp(path,"TEST.OVL")); opened=1; position=0; *handle=1; return FAT_OK;
}
static void close_file(unsigned char handle) { assert(handle==1 && opened); opened=0; ++closed; }
void basic_input_capture(void) { ++captures; }
static fat_status_t read_file(unsigned char handle,unsigned char* out,unsigned int count,unsigned int* done) {
    unsigned int n,i,remaining;
    assert(opened && handle==1); *done=0;
    if(!position) {
        assert(count==20); n=fault==SHORT_HEADER?19:20;
        memcpy(out,file_header,n);
    } else if(position<20+length) {
        /* Every payload request ends at a sector boundary or exact EOF.
         * No padding bytes may be copied into the overlay/BSS. */
        n=512-(position&511); remaining=20+length-position;
        if(n>remaining) n=remaining;
        assert(count==n && count<=512);
        if(payload_reads) assert(!(position&511));
        assert(captures>=3);
        if(payload_reads) assert(captures>last_payload_capture);
        last_payload_capture=captures;
        ++payload_reads;
        if(fault==READ_ERROR && position>=512) return FAT_ERR_READ;
        if(fault==SHORT_PAYLOAD && n==remaining) --n;
        for(i=0;i<n;++i) {
            out[i]=pattern(position-20+i);
            if(fault==BAD_CRC && position+i==19+length) out[i]^=1;
        }
    } else {
        assert(count==1); n=fault==EXTRA_BYTE?1:0; if(n) *out=0xAA;
    }
    position+=n; *done=n; return FAT_OK;
}
static void check(unsigned int bytes,unsigned char failure) {
    unsigned int crc=0xFFFFU,i,exact[4]; void* api;
    unsigned char* payload=(unsigned char*)APP_OVERLAY_BASE;
    length=bytes; fault=failure; opened=closed=0; captures=payload_reads=last_payload_capture=0;
    memset(file_header,0,sizeof file_header); memcpy(file_header,"J8OV",4);
    file_header[4]=fault==OLD_VERSION?24:25;
#ifdef _Z80
    file_header[5]=fault==WRONG_CPU?1:2;
#else
    file_header[5]=fault==WRONG_CPU?2:1;
#endif
    file_header[6]=fault==WRONG_ROLE?APP_OVERLAY_BASICDEV:APP_OVERLAY_BASICCTL;
    word(8,APP_OVERLAY_BASE); word(10,length); word(12,fault==LOW_ENTRY?APP_OVERLAY_BASE-1:APP_OVERLAY_BASE);
    word(14,fault==BAD_BSS?APP_OVERLAY_BASE:APP_OVERLAY_BASE+length); word(16,8);
    for(i=0;i<18;++i) crc=app_overlay_crc16(crc,file_header[i]);
    for(i=0;i<length;++i) crc=app_overlay_crc16(crc,pattern(i));
    word(18,crc);
    exact[0]=length+(fault==WRONG_TUPLE); exact[1]=fault==LOW_ENTRY?APP_OVERLAY_BASE-1:APP_OVERLAY_BASE;
    exact[2]=APP_OVERLAY_BASE+length; exact[3]=8;
    prefix_guard=0xC3; payload[length+8]=0xD4;
    memset(payload+length,0xA5,8); *((unsigned char*)APP_OVERLAY_SCRATCH)=0xE5;
    api=app_overlay_load("TEST.OVL",APP_OVERLAY_BASICCTL,1,exact);
    assert(closed==1 && !opened);
    assert(prefix_guard==0xC3 && payload[length+8]==0xD4);
    assert(*((unsigned char*)APP_OVERLAY_SCRATCH)==0xE5);
    if(!fault) {
        assert(api==payload && payload_reads && captures>=payload_reads+3);
        for(i=0;i<length;++i) assert(payload[i]==pattern(i));
        for(i=0;i<8;++i) assert(!payload[length+i]);
    } else {
        assert(!api);
        for(i=0;i<8;++i) assert(payload[length+i]==0xA5);
    }
}
static void run(void) {
    static const unsigned int sizes[]={1,491,492,493,511,512,513,1003,1004,1005,15096};
    unsigned char i;
    os->file_open_read=open_file; os->file_read=read_file; os->file_close=close_file;
    for(i=0;i<sizeof sizes/sizeof sizes[0];++i) check(sizes[i],VALID);
    for(i=SHORT_HEADER;i<=WRONG_TUPLE;++i) check(493,i);
}
#ifdef OVERLAY_Z80_TEST
void system_main(void) { run(); overlay_test_finished=1; overlay_test_stop(); }
#else
int main(void) {
    run(); puts("PASS: aligned overlay reads, exact tails, guards, faults and capture checkpoints"); return 0;
}
#endif
