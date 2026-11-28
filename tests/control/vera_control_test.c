#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_common.h"
#ifdef FOLLOWUP_Z80_TEST
volatile unsigned int followup_failure;
volatile unsigned char followup_finished;
void followup_stop(void) { for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { followup_failure=__LINE__; followup_finished=1; followup_stop(); } } while (0)
#endif

void transient_main(void);
static unsigned char mode, regs[32], cleared, exited, aborted, sprite;
static unsigned long address;
static unsigned int writes;
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* s) {
    if (strcmp(s,"VERA: aborted\n") == 0) {
        assert(cleared); ++aborted;
    }
}
void bdos_exit(unsigned char code) { assert(code == 1); ++exited; }
void app_print_fat_error(const char* c, const char* p, fat_status_t s) {
    (void)c; (void)p; (void)s; assert(0);
}
void app_vera_psg_command(int argc, char** argv) { (void)argc; (void)argv; assert(0); }
void platform_vera_write_reg(unsigned char r, unsigned char v) {
    regs[r] = v;
    if (r == 0) address = (address & 0x1FF00UL) | v;
    if (r == 1) address = (address & 0x100FFUL) | ((unsigned long)v << 8);
    if (r == 2) address = (address & 0xFFFFUL) | ((unsigned long)(v & 1) << 16);
    if (r == 3) {
        ++writes;
        if (address == 0x1FC06UL) sprite = v;
        if (regs[2] & 0x10) ++address;
    }
}
unsigned char platform_vera_read_reg(unsigned char r) { return regs[r]; }
void platform_vera_write_data0_seq(const unsigned char* b, unsigned int n) {
    while (n--) platform_vera_write_reg(3,*b++);
}
static void clear(void) {
    assert(regs[9] == 0x11 && regs[10] == 0x80 && regs[11] == 0x40);
    assert(regs[13] == 0x60 && regs[15] == 0x78 && sprite == 0);
    assert(regs[16] == 0 && regs[17] == 0 && regs[18] == 0 && regs[19] == 0);
    ++cleared;
}
static int args(char* b, char** v, int n) {
    (void)b; (void)n; v[0] = (char*)"VERA";
    v[1] = (char*)(mode < 2 ? "bitmap" : mode < 4 ? "tile" : "sprite");
    v[2] = (char*)(mode == 0 ? "bars" : mode == 1 ? "checker" : mode == 2 ? "demo" : mode == 3 ? "scroll" : "bounce");
    return 3;
}
static unsigned char poll(os_input_event_t* e) {
    unsigned int threshold = mode < 2 ? 320 : mode < 4 ? 4200 : 40;
    if (writes < threshold) return 0;
    e->type = INPUT_ADAPTER_MSG_KEY_CHAR; e->device = 0;
    e->value_lo = 3; e->value_hi = 0; return 1;
}
#ifdef FOLLOWUP_Z80_TEST
void system_main(void) {
    mode = *((volatile unsigned char*)0xF000);
#else
int main(int argc, char** argv) {
    assert(argc == 2); mode = (unsigned char)atoi(argv[1]);
#endif
    os->get_args = args; os->input_poll = poll; os->vera_clear = clear;
    transient_main();
    assert(exited == 1 && cleared == 1 && aborted == 1);
    assert(writes < (mode < 2 ? 500 : mode < 4 ? 4500 : 80));
#ifdef FOLLOWUP_Z80_TEST
    followup_finished=1; followup_stop();
#else
    puts("VERA cancellation cleanup passed"); return 0;
#endif
}
