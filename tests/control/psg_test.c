#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_common.h"
#include "app_vera_psg.h"
#include "platform.h"

#ifdef PSG_Z80_TEST
volatile unsigned int psg_test_failure;
volatile unsigned char psg_test_finished;
void psg_test_stop(void) { psg_test_finished = 1; for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { psg_test_failure = __LINE__; psg_test_finished = 1; psg_test_stop(); } } while (0)
#endif

static unsigned char mode, regs[32], mirror[64], active[4], enabled, activated;
static unsigned char aborted, timed_out, mismatch, completed, version, unknown;
static unsigned int writes, frames, sync_reads;
static unsigned long address;

void bdos_console_putc(char value) { (void)value; }
void bdos_console_puts(const char* text) {
    if (strstr(text, "PSG test: aborted")) aborted = 1;
    if (strstr(text, "PSG test: no VSYNC")) timed_out = 1;
    if (strstr(text, "PSG mirror mismatch")) mismatch = 1;
    if (strstr(text, "PSG test: mirror OK")) completed = 1;
    if (strstr(text, "VERA version bytes")) version = 1;
    if (strstr(text, "version register unavailable")) unknown = 1;
}
static void hex8(unsigned char value) { (void)value; }
static unsigned char poll(os_input_event_t* event) {
    if (mode != 16 && (mode != 4 || frames < 5)) return 0;
    event->type = INPUT_ADAPTER_MSG_KEY_CHAR; event->device = 0;
    event->value_lo = 3; event->value_hi = 0;
    return 1;
}
static int number(const char* text, unsigned int* result) {
    unsigned long value = 0;
    if (!*text) return 0;
    while (*text) {
        if (*text < '0' || *text > '9') return 0;
        value = value * 10 + (*text++ - '0');
        if (value > 65535UL) return 0;
    }
    *result = (unsigned int)value; return 1;
}
static int byte_number(const char* text, unsigned char* result) {
    unsigned int value;
    if (!number(text, &value) || value > 255) return 0;
    *result = (unsigned char)value; return 1;
}
void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    assert(reg < 32);
    /* Audio commands must not touch video geometry, IRQ enables, SD or PCM. */
    assert(reg <= 3 || reg == 5 || reg == 7);
    if (reg == 7) {
        assert(value == 1); regs[7] &= 0xFE; frames++; sync_reads = 0;
        return;
    }
    regs[reg] = value;
    if (reg == 0) address = (address & 0x1FF00UL) | value;
    if (reg == 1) address = (address & 0x100FFUL) | ((unsigned long)value << 8);
    if (reg == 2) address = (address & 0xFFFFUL) | ((unsigned long)(value & 1) << 16);
    if (reg != 3) return;
    assert(regs[5] == 0 && address >= 0x1F9C0UL && address < 0x1FA00UL);
    mirror[(unsigned int)(address - 0x1F9C0UL)] = value; writes++;
    if (address == 0x1F9C2UL) {
        enabled = (unsigned char)((value & 63) && (value & 0xC0));
        if (enabled) { memcpy(active, mirror, 4); activated++; }
    }
    if (regs[2] & 0x10) address++;
}
unsigned char platform_vera_read_reg(unsigned char reg) {
    if (reg == 7) {
        if (mode != 5 && ++sync_reads >= 2) regs[7] |= 1;
        return regs[7];
    }
    if (reg >= 9 && reg <= 12 && regs[5] == 0x7E) {
        if (reg == 9) return mode == 13 ? 0 : 'V';
        return (unsigned char)(reg - 8);
    }
    if (reg != 3) return regs[reg];
    assert(address >= 0x1F9C0UL && address < 0x1FA00UL);
    assert((regs[2] & 0xF8) == 0); /* Every mirror byte must be explicitly addressed. */
    return (unsigned char)(mirror[(unsigned int)(address - 0x1F9C0UL)] ^ (mode == 6 ? 1 : 0));
}
static void run(void) {
    char* argv[6];
    int argc = 3;
    unsigned char i, expected_volume = 32;
    memset(mirror, 0x55, sizeof(mirror));
    regs[6] = 0x40; regs[7] = 0xA4;
    os->console_put_hex8 = hex8; os->input_poll = poll;
    os->parse_number_arg = number; os->parse_number_u8_arg = byte_number;
    argv[0] = (char*)"VERA"; argv[1] = (char*)"PSG"; argv[2] = (char*)"test";
    if (mode >= 1 && mode <= 3) {
        argv[3] = (char*)(mode == 1 ? "noise" : "pulse"); argc = 4;
        if (mode >= 2) { argv[4] = (char*)(mode == 2 ? "left" : "right"); argc = 5; }
    } else if (mode == 7 || mode == 9 || mode == 11 || mode == 15) {
        argv[2] = (char*)"tone";
        argv[3] = (char*)(mode == 15 ? "65536" : "1181");
        argv[4] = (char*)(mode == 7 ? "64" : mode == 11 ? "0" : "32"); argc = 5;
        if (mode == 11) expected_volume = 0;
    } else if (mode == 8) argv[2] = (char*)"stop";
    else if (mode == 10) { argv[2] = (char*)"noise"; argv[3] = (char*)"16"; expected_volume = 16; argc = 4; }
    else if (mode == 12 || mode == 13) argv[2] = (char*)"status";
    else if (mode == 14) { argv[3] = (char*)"invalid"; argc = 4; }
    app_vera_psg_command(argc, argv);
    assert(regs[6] == 0x40 && (regs[7] & 0xFE) == 0xA4);
    if (mode == 7 || mode == 12 || mode == 13 || mode == 14 || mode == 15) {
        assert(writes == 0 && !activated);
        for (i = 0; i < 64; i++) assert(mirror[i] == 0x55);
        if (mode == 12) assert(version && !unknown);
        if (mode == 13) assert(unknown && !version);
        return;
    }
    if (mode == 8 || mode == 16) { assert(!enabled && writes == (mode == 8 ? 64 : 128)); }
    else {
        assert(active[0] == (mode == 1 || mode == 10 ? 0 : 0x9D) || mode == 11);
        assert(active[1] == (mode == 1 || mode == 10 ? 8 : 4) || mode == 11);
        if (mode != 11) {
            assert(activated == 1);
            assert(active[2] == (unsigned char)(expected_volume | (mode == 2 ? 0x40 : mode == 3 ? 0x80 : 0xC0)));
            assert(active[3] == (mode == 1 || mode == 10 ? 0xC0 : mode == 9 ? 0x20 : 0x3F));
        }
    }
    if (mode == 9 || mode == 10 || mode == 11) {
        assert(frames == 0 && mirror[2] == (unsigned char)(0xC0 | expected_volume));
        assert(enabled == (mode == 11 ? 0 : 1));
        if (mode == 11) assert(mirror[0] == 0x9D && mirror[1] == 4 && mirror[3] == 0x20);
        return;
    }
    for (i = 0; i < 64; i++) assert(mirror[i] == 0);
    assert(!enabled);
    if (mode == 16) assert(aborted && frames == 0 && !activated && !completed);
    else if (mode == 4) assert(aborted && frames == 5 && !completed);
    else if (mode == 5) assert(timed_out && frames == 1 && !completed);
    else if (mode == 6) assert(mismatch && frames == 0 && !completed);
    else if (mode != 8) assert(completed && frames == 120 && !aborted && !timed_out && !mismatch);
}
#ifdef PSG_Z80_TEST
void system_main(void) { mode = *((volatile unsigned char*)0xF000); run(); psg_test_finished = 1; psg_test_stop(); }
#else
int main(int argc, char** argv) {
    assert(argc == 2); mode = (unsigned char)(argv[1][0] - '0');
    if (argv[1][1]) mode = 10 + (unsigned char)(argv[1][1] - '0');
    assert(mode <= 16); run(); puts("PSG checks passed"); return 0;
}
#endif
