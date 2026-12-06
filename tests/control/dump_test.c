#include "app_common.h"
#include <assert.h>
#include <stdio.h>
#ifdef DUMP_Z80_TEST
volatile unsigned int dump_test_failure;
volatile unsigned char dump_test_finished;
void dump_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { dump_test_failure=__LINE__; dump_test_stop(); } } while(0)
#endif
static unsigned int rows, hex_bytes;
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* text) {
    if(text[0]=='|' && text[1]=='\n') { ++rows; assert(rows<=4096); }
}
static void hex8(unsigned char value) { (void)value; ++hex_bytes; }
static void hex16(unsigned int value) { assert(value==rows*16U); }
static void run(void) {
    os->console_put_hex8=hex8; os->console_put_hex16=hex16;
    /* The simulator's address space is readable flat memory, including address
     * zero. Count output instead of writing a megabyte of diagnostic text. */
    app_dump_memory_bytes((const unsigned char*)0,0,65535U);
    assert(rows==4096 && hex_bytes==65535U);
}
#ifdef DUMP_Z80_TEST
void system_main(void) { run(); dump_test_finished=1; dump_test_stop(); }
#else
int main(void) { run(); puts("PASS: maximum 16-bit dump length terminates without wrapping"); return 0; }
#endif
