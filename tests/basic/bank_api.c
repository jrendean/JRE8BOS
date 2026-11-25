#include "app_common.h"
#define CHECK(c) do { if(!(c)) { app_puts("FAIL BANK WRITE line "); app_put_dec16(__LINE__); app_putc('\n'); app_exit(1); return; } } while(0)
static unsigned char source[64],copy[64],banks[2],id;
static unsigned int count;
static memory_bank_object_info_t info;
static unsigned char status;
void transient_main(void) {
    unsigned int i;
    CHECK(app_get_version()>=0x002E);
    CHECK(app_mem_bank_alloc(&banks[0])==MEMORY_BANK_OK);
    CHECK(app_mem_bank_alloc(&banks[1])==MEMORY_BANK_OK);
    CHECK(app_mem_bank_object_register("RWTEST",0x8000U,banks,2,&id)==MEMORY_BANK_OK);
    CHECK(app_mem_bank_object_get(id,&info)==MEMORY_BANK_OK);
    CHECK(info.size==0x8000U && info.bank_count==2);
    CHECK(app_mem_bank_free(banks[0])==MEMORY_BANK_IN_USE);
    for(i=0;i<sizeof source;++i) source[i]=(unsigned char)(i*7+3);
    status=app_mem_bank_object_write(id,0x3FF0,source,64,&count);
    CHECK(status==MEMORY_BANK_OK && count==64);
    CHECK(app_mem_bank_object_read(id,0x3FF0,copy,64,&count)==MEMORY_BANK_OK && count==64);
    for(i=0;i<64;++i) CHECK(copy[i]==source[i]);
    CHECK(app_mem_bank_object_write(id,0x7FF0,source,64,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0, (const unsigned char*)0x4000,1,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0, (const unsigned char*)0x3FFF,2,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0, (const unsigned char*)0xFFF0,64,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0x8000U,source,0,&count)==MEMORY_BANK_OK && count==0);
    CHECK(app_mem_bank_object_write(id,0x8000U,source,1,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(255,0,source,1,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0,0,0,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0,source,1,0)==MEMORY_BANK_BAD_RANGE);
    CHECK(app_mem_bank_object_write(id,0x7FF0,source,16,&count)==MEMORY_BANK_OK && count==16);
    CHECK(app_mem_bank_object_read(id,0x7FF0,copy,64,&count)==MEMORY_BANK_OK && count==16);
    for(i=0;i<16;++i) CHECK(copy[i]==source[i]);
    CHECK(app_mem_bank_object_release(id)==MEMORY_BANK_OK);
    CHECK(app_mem_bank_object_write(id,0,source,1,&count)==MEMORY_BANK_NOT_FOUND && count==0);
    app_puts("PASS BANK WRITE\n"); app_exit_success();
}
