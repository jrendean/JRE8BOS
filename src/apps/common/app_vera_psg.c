#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_control.h"
#include "app_vera_psg.h"
#include "platform.h"

#define PSG_BASE 0x1F9C0UL
#define PSG_CTRL 5
#define PSG_ISR 7
#define PSG_DATA0 3
#define PSG_TEST_FRAMES 120u
#define PSG_SYNC_LIMIT 4096u
#define PSG_TEST_VOLUME 32

static void psg_address(unsigned long address, unsigned char increment) {
    platform_vera_write_reg(PSG_CTRL, 0);
    platform_vera_write_reg(0, (unsigned char)address);
    platform_vera_write_reg(1, (unsigned char)(address >> 8));
    platform_vera_write_reg(2, (unsigned char)(increment | ((address >> 16) & 1)));
}
static void psg_byte(unsigned long address, unsigned char value) {
    psg_address(address, 0);
    platform_vera_write_reg(PSG_DATA0, value);
}
static unsigned char psg_read(unsigned long address) {
    /* Physical Z80 DATA0 reads do not reliably auto-increment. These are VRAM
     * mirror bytes, not proof that the write-only sound engine is producing audio. */
    psg_address(address, 0);
    return platform_vera_read_reg(PSG_DATA0);
}
static void psg_stop(void) {
    unsigned char i;
    psg_address(PSG_BASE, 0x10);
    for (i = 0; i < 64; i++) platform_vera_write_reg(PSG_DATA0, 0);
}
static void psg_play(unsigned int frequency, unsigned char volume,
                     unsigned char waveform, unsigned char route) {
    psg_byte(PSG_BASE + 2, 0); /* Mute before changing the oscillator. */
    psg_address(PSG_BASE, 0x10);
    platform_vera_write_reg(PSG_DATA0, (unsigned char)frequency);
    platform_vera_write_reg(PSG_DATA0, (unsigned char)(frequency >> 8));
    platform_vera_write_reg(PSG_DATA0, 0);
    platform_vera_write_reg(PSG_DATA0, waveform);
    psg_byte(PSG_BASE + 2, (unsigned char)(route | volume));
}
static void psg_usage(void) {
    app_puts("PSG: test [pulse|noise] [both|left|right] | status | stop\n");
    app_puts("     tone rawfreq volume | noise volume (continuous until stop)\n");
    app_puts("rawfreq: 0-65535, volume: 0-63; test uses ch0, volume 32\n");
}
static void psg_print_bytes(const unsigned char* bytes) {
    unsigned char i;
    for (i = 0; i < 4; i++) { app_putc(' '); app_put_hex8(bytes[i]); }
    app_putc('\n');
}
static void psg_status(void) {
    unsigned char bytes[4], i, saved;
    saved = (unsigned char)(platform_vera_read_reg(PSG_CTRL) & 0x7F);
    platform_vera_write_reg(PSG_CTRL, 0x7E); /* DCSEL 63: version on newer cores. */
    for (i = 0; i < 4; i++) bytes[i] = platform_vera_read_reg((unsigned char)(9 + i));
    platform_vera_write_reg(PSG_CTRL, saved);
    if (bytes[0] == 'V') {
        app_puts("VERA version bytes (hex):"); psg_print_bytes(bytes);
    } else app_puts("VERA version register unavailable on this core\n");
    for (i = 0; i < 4; i++) bytes[i] = psg_read(PSG_BASE + i);
    app_puts("PSG ch0 VRAM mirror (hex):"); psg_print_bytes(bytes);
    app_puts("Mirror records host writes; it does not verify audible output.\n");
}
static void psg_test(unsigned char noise, unsigned char route) {
    unsigned char expected[4], actual[4], i, failed = 0;
    unsigned int frame, budget;
    unsigned char result = 0; /* 0 complete, 1 abort, 2 no sync, 3 mirror fault. */

    expected[0] = noise ? 0 : 0x9D;
    expected[1] = noise ? 8 : 4;
    expected[2] = (unsigned char)(route | PSG_TEST_VOLUME);
    expected[3] = noise ? 0xC0 : 0x3F; /* Pulse duty 50%, using the documented 63. */
    psg_stop();
    if (app_control_poll_abort()) { result = 1; goto done; }
    app_puts(noise ? "PSG noise test: ch0, raw $0800" : "PSG pulse test: ch0, raw $049D (~440Hz at 25MHz)");
    app_puts(route == 0x40 ? ", left\n" : route == 0x80 ? ", right\n" : ", both\n");
    app_puts("Volume 32; 120 video frames (~2s). Ctrl-C stops.\n");
    app_puts("Expected ch0 bytes (hex):"); psg_print_bytes(expected);
    psg_play(noise ? 0x0800 : 0x049D, PSG_TEST_VOLUME, expected[3], route);
    for (i = 0; i < 4; i++) {
        actual[i] = psg_read(PSG_BASE + i);
        if (actual[i] != expected[i]) failed = 1;
    }
    if (failed) { result = 3; goto done; }
    for (frame = 0; frame < PSG_TEST_FRAMES; frame++) {
        /* Consume only VSYNC's write-one-to-clear bit; never enable interrupts
         * or acknowledge the other status flags. Bound a missing video clock. */
        platform_vera_write_reg(PSG_ISR, 1);
        budget = PSG_SYNC_LIMIT;
        for (;;) {
            if (app_control_poll_abort()) { result = 1; goto done; }
            if (platform_vera_read_reg(PSG_ISR) & 1) break;
            if (--budget == 0) { result = 2; goto done; }
        }
    }
done:
    psg_stop();
    if (result == 1) app_puts("PSG test: aborted; all PSG channels stopped\n");
    else if (result == 2) app_puts("PSG test: no VSYNC; all PSG channels stopped\n");
    else if (result == 3) {
        app_puts("PSG mirror mismatch; actual ch0 bytes (hex):"); psg_print_bytes(actual);
        app_puts("PSG test: failed; all PSG channels stopped\n");
    } else app_puts("PSG test: mirror OK; all PSG channels stopped (listen/scope to verify audio)\n");
}
void app_vera_psg_command(int argc, char* argv[]) {
    unsigned int frequency;
    unsigned char volume, route = 0xC0, noise = 0;
    if (argc < 3) { psg_usage(); return; }
    if (app_strcmp(argv[2], "test") == 0) {
        if (argc > 5) { psg_usage(); return; }
        if (argc >= 4) {
            if (app_strcmp(argv[3], "noise") == 0) noise = 1;
            else if (app_strcmp(argv[3], "pulse") != 0) { psg_usage(); return; }
        }
        if (argc == 5) {
            if (app_strcmp(argv[4], "left") == 0) route = 0x40;
            else if (app_strcmp(argv[4], "right") == 0) route = 0x80;
            else if (app_strcmp(argv[4], "both") != 0) { psg_usage(); return; }
        }
        psg_test(noise, route); return;
    }
    if (app_strcmp(argv[2], "stop") == 0) {
        if (argc != 3) { psg_usage(); return; }
        psg_stop(); app_puts("All PSG channels stopped\n"); return;
    }
    if (app_strcmp(argv[2], "status") == 0) {
        if (argc != 3) { psg_usage(); return; }
        psg_status(); return;
    }
    if (app_strcmp(argv[2], "tone") == 0) {
        if (argc != 5 || !app_parse_number_arg(argv[3], &frequency) ||
            !app_parse_number_u8_arg(argv[4], &volume) || volume > 63) { psg_usage(); return; }
        psg_play(frequency, volume, 0x20, 0xC0);
    } else if (app_strcmp(argv[2], "noise") == 0) {
        if (argc != 4 || !app_parse_number_u8_arg(argv[3], &volume) || volume > 63) { psg_usage(); return; }
        psg_play(0x0800, volume, 0xC0, 0xC0);
    } else { psg_usage(); return; }
    app_puts("PSG ch0 continuous; use VERA PSG STOP to silence\n");
}
