/* Independent fault/ownership model for the actual BANK command implementation.
 * Small indexed cells stand in for the twelve sampled offsets in each bank. */
#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#undef os
static os_vector_table_t vectors;
#define os (&vectors)
#include "../../src/apps/utils/bank.c"
#ifdef BANK_DIAGNOSTIC_Z80_TEST
volatile unsigned int bank_diagnostic_failure;
volatile unsigned char bank_diagnostic_finished;
void bank_diagnostic_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { bank_diagnostic_failure=__LINE__; bank_diagnostic_stop(); } } while(0)
#endif
static unsigned char cells[384],saved[384],free_count,claimed,released,published;
static unsigned int reads,remaining,registered_size,probes;
static unsigned char inject,probe_error;
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* s) { (void)s; }
void bdos_exit(unsigned char code) { (void)code; }
void bdos_exit_success(void) {}
unsigned char app_control_poll_abort(void) { return 0; }
unsigned char app_platform_bank_select(unsigned char bank) { (void)bank;return MEMORY_BANK_OK; }
void app_platform_bank_flat(void) {}
static unsigned int cell(unsigned char bank,unsigned int offset) {
    unsigned char i;
    for(i=0;i<12 && verify_offset(i)!=offset;++i) {}
    assert(bank<32 && i<12);return bank*12+i;
}
unsigned char app_platform_bank_read_byte(unsigned char bank,unsigned int offset,unsigned char* out) {
    *out=cells[cell(bank,offset)];
    if(inject && reads>=288 && reads<544) *out^=1; /* Exactly 256 failures. */
    ++reads;return MEMORY_BANK_OK;
}
unsigned char app_platform_bank_write_byte(unsigned char bank,unsigned int offset,unsigned char value) {
    cells[cell(bank,offset)]=value;return MEMORY_BANK_OK;
}
unsigned char app_platform_bank_read(unsigned char bank,unsigned int offset,unsigned char* out,
                                    unsigned int length,unsigned int* count) {
    (void)bank;(void)offset;(void)out;(void)length;*count=0;return MEMORY_BANK_BAD_RANGE;
}
static fat_status_t open_file(const char* path,unsigned char* handle) {
    (void)path;*handle=0;return FAT_OK;
}
static void close_file(unsigned char handle) { assert(!handle); }
static void hex8(unsigned char n) { (void)n; }
static void hex16(unsigned int n) { (void)n; }
static unsigned char alloc(unsigned char* bank) {
    if(!free_count) return MEMORY_BANK_NO_FREE;
    --free_count;*bank=(unsigned char)(8+claimed++);return MEMORY_BANK_OK;
}
static unsigned char release(unsigned char bank) {
    assert(bank>=8 && bank<8+claimed);++released;++free_count;return MEMORY_BANK_OK;
}
static unsigned char publish(const char* name,unsigned int size,const unsigned char* banks,
                             unsigned char count,unsigned char* id) {
    (void)name;assert(count==claimed-released && (!count || banks[0]==8));
    registered_size=size;published=1;*id=0;return MEMORY_BANK_OK;
}
static fat_status_t probe(unsigned char handle,unsigned char* out,unsigned int max,unsigned int* count) {
    assert(!handle && max==1);++probes;*count=0;
    if(probe_error) return FAT_ERR_READ;
    if(remaining) {--remaining;*count=1;*out=0xA5;}
    return FAT_OK;
}
fat_status_t app_platform_bank_file_read(unsigned char bank,unsigned int offset,unsigned char handle,
                                        unsigned int max,unsigned int* count) {
    unsigned int n=remaining;
    assert(bank>=8 && offset<16384 && !handle);
    if(n>max) n=max;
    *count=n;remaining-=n;return FAT_OK;
}
static void load_case(unsigned int size,unsigned char available,unsigned char error,unsigned char success) {
    free_count=available;claimed=released=published=0;probes=0;probe_error=error;remaining=size;
    assert(bank_load_file_allocated("TEST.BIN")==success);
    assert(published==success);
    if(success) assert(registered_size==size && !remaining);
    else assert(claimed==released && free_count==available);
}
static void run(void) {
    unsigned int i;
    vectors.console_put_hex8=hex8;vectors.console_put_hex16=hex16;vectors.console_put_dec16=hex16;
    vectors.file_open_read=open_file;vectors.file_close=close_file;vectors.file_read=probe;
    vectors.mem_bank_alloc=alloc;vectors.mem_bank_free=release;vectors.mem_bank_object_register=publish;
    for(i=0;i<sizeof cells;++i) cells[i]=(unsigned char)(i*7+3);
    memcpy(saved,cells,sizeof cells);inject=1;
    assert(!verify_scan(8,24));assert(reads==576 && !memcmp(saved,cells,sizeof cells));
    inject=0;reads=0;assert(verify_scan(8,24) && !memcmp(saved,cells,sizeof cells));
    load_case(0,0,0,1);assert(probes==1);
    load_case(16384,1,0,1);assert(probes==1);
    load_case(32768U,2,0,1);assert(probes==1);
    load_case(16385,1,0,0);assert(probes==1);
    load_case(16384,1,1,0);assert(probes==1);
}
#ifdef BANK_DIAGNOSTIC_Z80_TEST
void system_main(void) { run();bank_diagnostic_finished=1;bank_diagnostic_stop(); }
#else
int main(void) { run();puts("PASS: BANK failure count, restoration and EOF without a spare bank");return 0; }
#endif
