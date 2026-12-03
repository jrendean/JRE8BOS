#include "app_common.h"
#include "app_sprite_load.h"
#include <string.h>
#include <stdio.h>
static unsigned char scratch[64],image[128],opened,closed,fail_open,fail_read,cancel_at,checks,hidden;
static unsigned int length,position,written,chunk;
static unsigned long address;
volatile unsigned int sprite_test_failure;
volatile unsigned char sprite_test_finished;
#define CHECK(c) do { if(!(c)) { sprite_test_failure=__LINE__; return; } } while(0)
static fat_status_t open_file(const char* path,unsigned char* handle) {
    (void)path; ++opened; *handle=1; return fail_open?FAT_ERR_READ:FAT_OK;
}
static fat_status_t read_file(unsigned char handle,unsigned char* data,unsigned int n,unsigned int* count) {
    unsigned int i; (void)handle;
    if(fail_read && position>=64) return FAT_ERR_READ;
    if(n>length-position) n=length-position; if(n>chunk) n=chunk;
    for(i=0;i<n;++i) data[i]=(unsigned char)((position+i)^0x5A);
    position+=n; *count=n; return FAT_OK;
}
static void close_file(unsigned char handle) { (void)handle; ++closed; }
static unsigned char cancel(void) { return (unsigned char)(cancel_at && ++checks==cancel_at); }
void app_vera_set_vram_addr(unsigned long at,unsigned char increment) { (void)increment; address=at; }
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    if(address==0x1FC06UL && reg==3 && !value) hidden=1;
    else sprite_test_failure=__LINE__;
}
void app_vera_write_vram(const unsigned char* bytes,unsigned int count) {
    if(address<0x1D000UL || address+count>0x1D080UL) { sprite_test_failure=__LINE__; return; }
    memcpy(image+(unsigned int)(address-0x1D000UL),bytes,count); written+=count;
}
static void reset(unsigned int size) {
    length=size; position=written=0; chunk=64;
    opened=closed=fail_open=fail_read=cancel_at=checks=hidden=0; memset(image,0,sizeof image);
}
static void run(void) {
    unsigned int i;
    os->file_open_read=open_file; os->file_read=read_file; os->file_close=close_file;
    reset(128); CHECK(app_sprite_load_16("ok",0x1D000UL,scratch,cancel));
    /* Visibility belongs to the caller; loading must not hide hardware slot 0
     * when another slot/resource is the one being replaced. */
    CHECK(opened==1 && closed==1 && !hidden && written==128);
    for(i=0;i<128;++i) CHECK(image[i]==(unsigned char)(i^0x5A));
    reset(128); chunk=17; CHECK(app_sprite_load_16("partial",0x1D000UL,scratch,cancel) && closed==1 && written==128);
    reset(127); CHECK(!app_sprite_load_16("short",0x1D000UL,scratch,cancel) && closed==1);
    reset(129); CHECK(!app_sprite_load_16("long",0x1D000UL,scratch,cancel) && closed==1 && written==128);
    reset(0); CHECK(!app_sprite_load_16("empty",0x1D000UL,scratch,cancel) && closed==1);
    reset(128); fail_open=1; CHECK(!app_sprite_load_16("missing",0x1D000UL,scratch,cancel) && !closed && !written);
    reset(128); fail_read=1; CHECK(!app_sprite_load_16("error",0x1D000UL,scratch,cancel) && closed==1 && written==64);
    reset(128); cancel_at=2; CHECK(!app_sprite_load_16("cancel",0x1D000UL,scratch,cancel) && closed==1 && written==64);
    reset(128); CHECK(!app_sprite_load_16("bad",0xF000UL,scratch,0) && !opened && !hidden);
    CHECK(!app_sprite_load_16("bad",0x1D001UL,scratch,0) && !opened);
    CHECK(!app_sprite_load_16("bad",0x1F960UL,scratch,0) && !opened);
    CHECK(!app_sprite_load_16("bad",0x1D000UL,0,0) && !opened);
    CHECK(!sprite_test_failure); sprite_test_finished=1;
}
#ifdef _Z80
void sprite_test_stop(void) { for(;;) {} }
void system_main(void) { run(); sprite_test_stop(); }
#else
int main(void) { run(); if(sprite_test_failure) { printf("FAIL sprite loader %u\n",sprite_test_failure); return 1; } puts("PASS: sprite exact-size loading, partial reads, bounds, errors and cancellation"); return 0; }
#endif
