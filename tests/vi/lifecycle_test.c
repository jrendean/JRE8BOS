/* Exercise the real frontend with an independent catalog/allocator fake.
 * A cached launch clears BSS, but preserves the previous initialized DATA. */
#include "../../src/apps/os/vi/vi.h"
#include "app_common.h"
#include "app_file_overlay.h"
#include <stdio.h>
#include <string.h>
#undef os
static os_vector_table_t services;
#define os (&services)
#define ELIB_CODE_BYTES 128
#define ELIB_CODE_ENTRY 0x4200
#define ELIB_CODE_BSS 0x4300
#define ELIB_CODE_BSS_BYTES 1
#define VI_CODE_BYTES 128
#define VI_CODE_ENTRY 0x4200
#define VI_CODE_BSS 0x4300
#define VI_CODE_BSS_BYTES 1
#include "../../src/apps/os/vi/vi_app.c"

volatile unsigned int vi_lifecycle_failure;
volatile unsigned char vi_lifecycle_finished;
static unsigned char allocations,fail_at,registrations,releases,foreign_release,exit_code;
static unsigned char occupied[4],owned[4],freed;
#define CHECK(c) do { if(!(c)) { vi_lifecycle_failure=__LINE__; return; } } while(0)
static int arguments(char* buffer,char* argv[],int maximum) {
    static char filename[]="TEST.TXT";
    (void)buffer; (void)maximum; argv[1]=filename; return 2;
}
static unsigned char resolve(const char* path,char* out,unsigned int n,unsigned char cwd) {
    (void)n; (void)cwd; strcpy(out,path); return 1;
}
static unsigned char allocate(unsigned char* bank) {
    ++allocations;
    if(allocations==fail_at) return MEMORY_BANK_NO_FREE;
    *bank=allocations+7; return MEMORY_BANK_OK;
}
static unsigned char free_bank(unsigned char bank) {
    (void)bank; ++freed; return MEMORY_BANK_OK;
}
static unsigned char register_object(const char* name,unsigned int size,
    const unsigned char* banks,unsigned char count,unsigned char* id) {
    unsigned char i;
    (void)name; (void)size; (void)banks; (void)count;
    ++registrations;
    for(i=0;i<4;++i) if(!occupied[i]) {
        occupied[i]=owned[i]=1; *id=i; return MEMORY_BANK_OK;
    }
    return MEMORY_BANK_NO_FREE;
}
static unsigned char release_object(unsigned char id) {
    ++releases;
    if(id>=4 || !owned[id]) { foreign_release=1; return MEMORY_BANK_NOT_FOUND; }
    occupied[id]=owned[id]=0; return MEMORY_BANK_OK;
}
static unsigned char read_object(unsigned char id,unsigned int at,unsigned char* out,
    unsigned int n,unsigned int* done) {
    (void)id; (void)at; (void)out; *done=n; return MEMORY_BANK_OK;
}
static unsigned char write_object(unsigned char id,unsigned int at,const unsigned char* in,
    unsigned int n,unsigned int* done) {
    (void)id; (void)at; (void)in; *done=n; return MEMORY_BANK_OK;
}
static unsigned char store(unsigned char id,unsigned int at,unsigned int n,unsigned char* data) {
    (void)id; (void)at; (void)n; (void)data; return 1;
}
static unsigned char quit(vi_state* v) { (void)v; return VI_QUIT; }
static const vi_api editor={{store},quit};
void* app_overlay_load(const char* path,unsigned char kind,unsigned int n,const unsigned int* exact) {
    (void)path; (void)kind; (void)n; (void)exact; return (void*)&editor;
}
unsigned char app_file_picker(char* path,const char* initial,unsigned char flags) {
    (void)path; (void)initial; (void)flags;
    vi_lifecycle_failure=__LINE__; return 0; /* Ownership fixture never browses. */
}
void bdos_console_puts(const char* text) { (void)text; }
void bdos_exit(unsigned char code) { exit_code=code; }
static void launch(unsigned char fail) {
    /* Model startup's BSS reset without restoring cache_object in DATA. */
    memset(&state,0,sizeof state);
    allocations=registrations=releases=foreign_release=freed=exit_code=0;
    fail_at=fail; transient_main();
}
static void test(void) {
    services.get_args=arguments; services.path_resolve=resolve;
    services.mem_bank_alloc=allocate; services.mem_bank_free=free_bank;
    services.mem_bank_object_register=register_object;
    services.mem_bank_object_release=release_object;
    services.mem_bank_object_read=read_object; services.mem_bank_object_write=write_object;
    launch(0); CHECK(!exit_code && releases==2 && !foreign_release);
    CHECK(!occupied[0] && !occupied[1]);
    /* Another consumer now owns the old code-cache ID. */
    occupied[1]=1;
    launch(1); CHECK(exit_code && !releases && !foreign_release && occupied[1]);
    launch(2); CHECK(exit_code && !releases && freed==1 && occupied[1]);
    launch(3); CHECK(exit_code && releases==1 && !foreign_release && occupied[1]);
    launch(4); CHECK(exit_code && releases==1 && freed==1 && !foreign_release && occupied[1]);
    launch(0); CHECK(!exit_code && releases==2 && !foreign_release && occupied[1]);
    occupied[0]=occupied[2]=occupied[3]=1;
    launch(0); CHECK(exit_code && !releases && freed==2 && !foreign_release);
    vi_lifecycle_finished=1;
}
void vi_lifecycle_stop(void) {}
#ifdef VI_LIFECYCLE_Z80
void system_main(void) { test(); vi_lifecycle_stop(); }
#else
int main(void) {
    test(); vi_lifecycle_stop();
    if(vi_lifecycle_failure) { printf("VI lifecycle failure at %u\n",vi_lifecycle_failure); return 1; }
    puts("PASS: VI cached relaunch ownership and allocation failure cleanup"); return 0;
}
#endif
