#include "app_resource_internal.h"
#include <stdio.h>
#include <string.h>
/* Independent forward-only file and finite bank/catalog model. No payload
 * array is needed: validate every bank range and registered ownership instead. */
static unsigned long file_size,file_position;
static unsigned char limit,live,banks[24],owners[24],objects[4][4],counts[4];
static unsigned int sizes[4],short_read;
static unsigned char closes,probe_error,bank_error,catalog_error,cancel_at,checks;
static unsigned char alloc_error;
volatile unsigned int resource_eof_failure;
volatile unsigned char resource_eof_finished;
#define CHECK(c) do { if(!(c)) { resource_eof_failure=__LINE__; return; } } while(0)
static fat_status_t open_file(const char* name,unsigned char* handle) {
    (void)name; *handle=1; return FAT_OK;
}
static void close_file(unsigned char handle) { (void)handle; ++closes; }
static unsigned char allocate(unsigned char* bank) {
    unsigned char i;
    if(alloc_error) return alloc_error;
    if(live==limit) return MEMORY_BANK_NO_FREE;
    for(i=0;i<24;++i) if(!banks[i]) { banks[i]=1; ++live; *bank=i+8; return MEMORY_BANK_OK; }
    return MEMORY_BANK_NO_FREE;
}
static unsigned char free_bank(unsigned char bank) {
    if(bank<8 || bank>=32 || !banks[bank-8] || owners[bank-8]) {
        resource_eof_failure=__LINE__; return MEMORY_BANK_BAD_RANGE;
    }
    banks[bank-8]=0; --live; return MEMORY_BANK_OK;
}
static unsigned int available(unsigned int n) {
    if((unsigned long)n>file_size-file_position) n=(unsigned int)(file_size-file_position);
    if(short_read && n>short_read) n=short_read;
    return n;
}
static fat_status_t read_bank(unsigned char bank,unsigned int offset,unsigned char handle,
    unsigned int n,unsigned int* done) {
    (void)handle;
    if(bank<8 || bank>=32 || !banks[bank-8] || owners[bank-8] ||
       offset!=((unsigned int)(file_position%65535UL)&16383U) || n>16384U-offset) {
        resource_eof_failure=__LINE__; return FAT_ERR_READ;
    }
    if(bank_error) return FAT_ERR_READ;
    *done=available(n); file_position+=*done; return FAT_OK;
}
static fat_status_t read_file(unsigned char handle,unsigned char* data,unsigned int n,unsigned int* done) {
    (void)handle;
    if(probe_error) return FAT_ERR_READ;
    *done=available(n); if(*done) *data=0xA5;
    file_position+=*done; return FAT_OK;
}
static unsigned char register_object(const char* name,unsigned int n,const unsigned char* list,
    unsigned char count,unsigned char* id) {
    unsigned char i,j;
    (void)name; *id=0; /* Failure may clobber this output; callers must not publish it. */
    if(catalog_error) return MEMORY_BANK_NO_FREE;
    for(i=0;i<4;++i) if(!counts[i] && !sizes[i]) {
        if(count!=(n?(unsigned char)((n-1)/16384U+1):0)) {
            resource_eof_failure=__LINE__; return MEMORY_BANK_BAD_RANGE;
        }
        for(j=0;j<count;++j) {
            if(list[j]<8 || list[j]>=32 || !banks[list[j]-8] || owners[list[j]-8]) {
                resource_eof_failure=__LINE__; return MEMORY_BANK_BAD_RANGE;
            }
            owners[list[j]-8]=1; objects[i][j]=list[j];
        }
        counts[i]=count; sizes[i]=n; *id=i; return MEMORY_BANK_OK;
    }
    return MEMORY_BANK_NO_FREE;
}
static unsigned char release_object(unsigned char id) {
    unsigned char bank;
    if(id>=4) { resource_eof_failure=__LINE__; return MEMORY_BANK_BAD_RANGE; }
    while(counts[id]) {
        bank=objects[id][--counts[id]]; owners[bank-8]=0;
        if(free_bank(bank)!=MEMORY_BANK_OK) return MEMORY_BANK_BAD_RANGE;
    }
    sizes[id]=0; return MEMORY_BANK_OK;
}
unsigned char app_control_poll_abort(void) { return cancel_at && ++checks==cancel_at; }
/* File-view transfer functions are outside this loader fixture's scope. */
unsigned char app_resource_read(unsigned char id,unsigned int at,unsigned char* out,unsigned int n) {
    (void)id; (void)at; (void)out; (void)n; return 0;
}
unsigned char app_resource_write(unsigned char id,unsigned int at,const unsigned char* in,unsigned int n) {
    (void)id; (void)at; (void)in; (void)n; return 0;
}
static void reset(unsigned long n,unsigned char free_banks) {
    file_size=n; file_position=0; limit=free_banks; live=closes=0;
    probe_error=bank_error=catalog_error=cancel_at=checks=0; short_read=0;
    alloc_error=0;
    memset(banks,0,sizeof banks); memset(owners,0,sizeof owners);
    memset(counts,0,sizeof counts); memset(sizes,0,sizeof sizes);
}
static void single(unsigned long n,unsigned char free_banks,app_resource_status_t expected) {
    unsigned char id=0xAA;
    app_resource_status_t result;
    reset(n,free_banks); result=app_resource_load_file("TEST.BIN",&id);
    if(result!=expected) {
#ifndef RESOURCE_EOF_Z80
        printf("EOF bytes=%lu banks=%u result=%u expected=%u\n",n,free_banks,result,expected);
#endif
        resource_eof_failure=__LINE__;
    }
    if(result==APP_RESOURCE_OK) {
        if(sizes[id]!=(unsigned int)n) resource_eof_failure=__LINE__;
        release_object(id);
    } else if(id!=0xAA) resource_eof_failure=__LINE__;
    if(live || closes!=1) resource_eof_failure=__LINE__;
}
static void test(void) {
    app_resource_file file; unsigned char i,id; unsigned int size;
    os->file_open_read=open_file; os->file_close=close_file; os->file_read=read_file;
    os->mem_bank_alloc=allocate; os->mem_bank_free=free_bank;
    os->mem_bank_file_read=read_bank; os->mem_bank_object_register=register_object;
    os->mem_bank_object_release=release_object;
    /* Run all four scarcity cases before stopping, so the old implementation
     * reports every bank-boundary failure rather than just the empty stream. */
    for(i=0;i<4;++i) single((unsigned long)i*16384UL,i,APP_RESOURCE_OK);
    CHECK(!resource_eof_failure);
    for(i=0;i<4;++i) {
        single((unsigned long)i*16384UL,i+1,APP_RESOURCE_OK);
        single((unsigned long)i*16384UL+1,i,APP_RESOURCE_BANK_ERROR);
    }
    single(65535UL,4,APP_RESOURCE_OK); single(65536UL,4,APP_RESOURCE_TOO_LARGE);
    CHECK(!resource_eof_failure);
    reset(16384UL,1); short_read=503; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_OK && sizes[id]==16384U);
    release_object(id); CHECK(!live && closes==1);
    reset(0,0); probe_error=1; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_FILE_ERROR && id==0xAA && !live && closes==1);
    reset(0,0); catalog_error=1; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_CATALOG_FULL && id==0xAA && !live && closes==1);
    reset(0,0); alloc_error=MEMORY_BANK_RESERVED; probe_error=1; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_BANK_ERROR && id==0xAA && !live && closes==1);
    reset(16384UL,1); catalog_error=1; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_CATALOG_FULL && id==0xAA && !live);
    reset(16384UL,1); bank_error=1; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_FILE_ERROR && !live && closes==1);
    reset(16384UL,1); cancel_at=3; id=0xAA;
    CHECK(app_resource_load_file("TEST.BIN",&id)==APP_RESOURCE_ABORTED && !live && closes==1);
    reset(0,0); id=0xAA; size=1;
    CHECK(app_resource_load_part(1,"TEST.BIN",&id,&size)==APP_RESOURCE_OK && !size && id==255);
    reset(65535UL,4);
    CHECK(app_resource_file_load("TEST.BIN",&file)==APP_RESOURCE_OK && file.size==65535UL && file.count==1);
    app_resource_file_release(&file); CHECK(!live && closes==1);
    reset(65535UL+16384UL,5);
    CHECK(app_resource_file_load("TEST.BIN",&file)==APP_RESOURCE_OK && file.size==81919UL && file.count==2);
    app_resource_file_release(&file); CHECK(!live && closes==1);
    reset(65535UL+16385UL,5);
    CHECK(app_resource_file_load("TEST.BIN",&file)==APP_RESOURCE_BANK_ERROR && !file.count && !live && closes==1);
    reset(262140UL,16);
    CHECK(app_resource_file_load("TEST.BIN",&file)==APP_RESOURCE_OK && file.size==262140UL && file.count==4);
    app_resource_file_release(&file); CHECK(!live && closes==1);
    reset(262141UL,16);
    CHECK(app_resource_file_load("TEST.BIN",&file)==APP_RESOURCE_TOO_LARGE && !file.count && !live && closes==1);
    resource_eof_finished=1;
}
void resource_eof_stop(void) {}
#ifdef RESOURCE_EOF_Z80
void system_main(void) { test(); resource_eof_stop(); }
#else
int main(void) {
    test(); resource_eof_stop();
    if(resource_eof_failure) { printf("Resource EOF failure at %u\n",resource_eof_failure); return 1; }
    puts("PASS: resource EOF with exact free banks, segmented files and failure cleanup"); return 0;
}
#endif
