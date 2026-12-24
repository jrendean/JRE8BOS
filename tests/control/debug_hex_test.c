/* Guard callbacks detect header parsing before the whole header is present.
 * Valid EOF is also checked through the same production field parsers. */
#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "sys_util.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* z88dk's libc fastcall macro must not rewrite the OS vector member name. */
#undef strlen
#undef os
static os_vector_table_t vectors;
#define os (&vectors)
#include "../../src/apps/utils/debug.c"
#ifdef DEBUG_HEX_Z80_TEST
volatile unsigned int debug_hex_failure;
volatile unsigned char debug_hex_finished;
void debug_hex_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { debug_hex_failure=__LINE__;debug_hex_stop(); } } while(0)
#endif
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* s) { (void)s; }
void app_run_program(unsigned int address) { (void)address; }
void app_platform_dump_registers(void) {}
void app_dump_memory_bytes(const unsigned char* data,unsigned int address,unsigned int count) {
    (void)data;(void)address;(void)count;
}
static int byte(const char* s,unsigned char* value) {
    assert(strlen(s)>=2);return sys_parse_hex_byte(s,value);
}
static int word(const char* s,unsigned int* value) {
    assert(strlen(s)>=4);return sys_parse_hex_word(s,value);
}
static unsigned int length(const char* s) { return (unsigned int)strlen(s); }
static void run(void) {
    char line[12];unsigned int n,loaded=7,entry=123;unsigned char valid=1;
    vectors.strlen=length;vectors.parse_hex_byte=byte;vectors.parse_hex_word=word;
    for(n=1;n<11;++n) {
        memset(line,'0',sizeof line);line[0]=':';line[n]=0;
        assert(load_intel_hex_line(line,&loaded,&entry,&valid)==-1);
        assert(loaded==7 && entry==123 && valid==1);
    }
    assert(load_intel_hex_line(":00000001FF",&loaded,&entry,&valid)==1);
    assert(load_intel_hex_line(":0000000100",&loaded,&entry,&valid)==-1);
}
#ifdef DEBUG_HEX_Z80_TEST
void system_main(void) { run();debug_hex_finished=1;debug_hex_stop(); }
#else
int main(void) { run();puts("PASS: DEBUG short Intel HEX headers and checked EOF");return 0; }
#endif
