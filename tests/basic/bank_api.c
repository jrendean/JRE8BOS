#include "app_common.h"
#include "app_path.h"
#include <string.h>
#define CHECK(c) do { if(!(c)) { failure=__LINE__; goto failed; } } while(0)
#ifdef __CC65__
#pragma data-name(push,"BANKDATA")
#endif
static unsigned char source[514]={1},copy[514]={1},banks[2]={1},id=1;
static const unsigned int lengths[]={0,1,15,16,17,31,32,33,255,256,257,511,512,513};
static unsigned int count=1,failure=1;
static memory_bank_object_info_t info={1};
static unsigned char status=1;
static unsigned char reused=1;
/* Deliberately poison the byte after NUL: empty-path handling must not use it. */
static char empty_drive[2]={0,':'};
#ifdef __CC65__
#pragma data-name(pop)
#endif
void transient_main(void) {
    unsigned int i,j,n,at;
    /* Services map $4000-$7FFF; both probe buffers must remain flat. */
    CHECK((unsigned int)source+sizeof source<=0x4000U);
    CHECK((unsigned int)copy+sizeof copy<=0x4000U);
    CHECK(app_get_version()>=0x002E);
    CHECK(app_path_is_current_drive(empty_drive));
    CHECK(app_mem_bank_alloc(&banks[0])==MEMORY_BANK_OK);
    CHECK(app_mem_bank_alloc(&banks[1])==MEMORY_BANK_OK);
    /* Invalid capacity must not publish a descriptor or claim either bank. */
    CHECK(app_mem_bank_object_register("BAD",1,0,0,&id)==MEMORY_BANK_BAD_RANGE);
    CHECK(app_mem_bank_object_register("BAD",0x4001U,banks,1,&id)==MEMORY_BANK_BAD_RANGE);
    CHECK(app_mem_bank_object_register("BAD",0x8001U,banks,2,&id)==MEMORY_BANK_BAD_RANGE);
    CHECK(app_mem_bank_object_register("RWTEST",0x8000U,banks,2,&id)==MEMORY_BANK_OK);
    CHECK(app_mem_bank_object_get(id,&info)==MEMORY_BANK_OK);
    CHECK(info.size==0x8000U && info.bank_count==2);
    CHECK(app_mem_bank_free(banks[0])==MEMORY_BANK_IN_USE);
    /* Give each 256-byte page a different pattern to catch wrapped pointers. */
    for(i=0;i<sizeof source;++i) source[i]=(unsigned char)(i*7+3+(i>>8)*31);
    status=app_mem_bank_object_write(id,0x3FF0,source,64,&count);
    CHECK(status==MEMORY_BANK_OK && count==64);
    CHECK(app_mem_bank_object_read(id,0x3FF0,copy,64,&count)==MEMORY_BANK_OK && count==64);
    for(i=0;i<64;++i) CHECK(copy[i]==source[i]);
    /* Contiguous 256-byte reads exercise the resident direct path; larger
     * reads and physical-boundary splits cover the retained bounce path. */
    for(at=0x200;at<=0x3FF0;at+=0x3DF0) for(j=0;j<sizeof lengths/sizeof lengths[0];++j) {
        n=lengths[j];
        status=app_mem_bank_object_write(id,at,source,n,&count);
        if(status!=MEMORY_BANK_OK || count!=n) {
            app_puts("BANK write at/count/status: ");app_put_dec16(at);app_putc('/');
            app_put_dec16(n);app_putc('/');app_put_dec16(status);app_putc('\n');
            app_puts("source/id/done: ");app_put_dec16((unsigned int)source);app_putc('/');
            app_put_dec16(id);app_putc('/');app_put_dec16(count);app_putc('\n');
            app_mem_bank_object_get(id,&info);app_puts("size/banks: ");app_put_dec16(info.size);app_putc('/');app_put_dec16(info.bank_count);app_putc('\n');
        }
        CHECK(status==MEMORY_BANK_OK && count==n);
        for(i=0;i<sizeof copy;++i) copy[i]=0xA5;
        CHECK(app_mem_bank_object_read(id,at,copy,n,&count)==MEMORY_BANK_OK && count==n);
        for(i=0;i<n;++i) CHECK(copy[i]==source[i]);
        CHECK(copy[n]==0xA5);
    }
    CHECK(app_mem_bank_object_write(id,0x7FF0,source,64,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    CHECK(app_mem_bank_object_write(id,0x7F00,source,256,&count)==MEMORY_BANK_OK && count==256);
    CHECK(app_mem_bank_object_write(id,0x7F00,source,257,&count)==MEMORY_BANK_BAD_RANGE && count==0);
    memset(copy,0xA5,sizeof copy);
    CHECK(app_mem_bank_object_read(id,0x7F00,copy,513,&count)==MEMORY_BANK_OK && count==256);
    for(i=0;i<256;++i) CHECK(copy[i]==source[i]);
    CHECK(copy[256]==0xA5);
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
    if(app_get_version()>=0x002F) {
        CHECK(app_mem_bank_object_truncate(255,0)==MEMORY_BANK_BAD_RANGE);
        CHECK(app_mem_bank_object_truncate(id,0x8001U)==MEMORY_BANK_BAD_RANGE);
        CHECK(app_mem_bank_object_get(id,&info)==MEMORY_BANK_OK && info.size==0x8000U && info.bank_count==2);
        CHECK(app_mem_bank_object_truncate(id,0x8000U)==MEMORY_BANK_OK);
        CHECK(app_mem_bank_object_truncate(id,0x4001U)==MEMORY_BANK_OK);
        CHECK(app_mem_bank_object_get(id,&info)==MEMORY_BANK_OK && info.bank_count==2);
        CHECK(app_mem_bank_object_truncate(id,0x4000U)==MEMORY_BANK_OK);
        CHECK(app_mem_bank_object_get(id,&info)==MEMORY_BANK_OK && info.size==0x4000U && info.bank_count==1);
        CHECK(app_mem_bank_is_allocated(banks[1],&status)==MEMORY_BANK_OK && !status);
        CHECK(app_mem_bank_free(banks[0])==MEMORY_BANK_IN_USE);
        CHECK(app_mem_bank_object_read(id,0x3FF0,copy,64,&count)==MEMORY_BANK_OK && count==16);
        for(i=0;i<16;++i) CHECK(copy[i]==source[i]);
        CHECK(app_mem_bank_object_write(id,0x4000U,source,1,&count)==MEMORY_BANK_BAD_RANGE && !count);
        CHECK(app_mem_bank_alloc(&reused)==MEMORY_BANK_OK && reused==banks[1]);
        CHECK(app_mem_bank_free(reused)==MEMORY_BANK_OK);
        CHECK(app_mem_bank_object_truncate(id,0)==MEMORY_BANK_OK);
        CHECK(app_mem_bank_object_get(id,&info)==MEMORY_BANK_OK && !info.size && !info.bank_count);
        CHECK(app_mem_bank_is_allocated(banks[0],&status)==MEMORY_BANK_OK && !status);
        CHECK(app_mem_bank_object_read(id,0,copy,1,&count)==MEMORY_BANK_OK && !count);
    }
    CHECK(app_mem_bank_object_release(id)==MEMORY_BANK_OK);
    if(app_get_version()>=0x002F) CHECK(app_mem_bank_object_truncate(id,0)==MEMORY_BANK_NOT_FOUND);
    CHECK(app_mem_bank_object_write(id,0,source,1,&count)==MEMORY_BANK_NOT_FOUND && count==0);
    app_puts("PASS BANK WRITE\n"); app_exit_success(); return;
failed:
    app_puts("FAIL BANK WRITE line "); app_put_dec16(failure); app_putc('\n'); app_exit(1);
}
