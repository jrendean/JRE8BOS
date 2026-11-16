#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_common.h"

#ifdef GAME_Z80_TEST
/* Stop the CPU runner at a C symbol and leave a failure line in RAM. */
volatile unsigned int game_test_failure;
volatile unsigned char game_test_finished;
void game_test_stop(void) { game_test_finished = 1; for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { game_test_failure = __LINE__; game_test_finished = 1; game_test_stop(); } } while (0)
#define app_platform_vera_write_reg model_vera_write_reg
#define app_platform_vera_read_reg model_vera_read_reg
#endif

void transient_main(void);

static unsigned char registers[32], palette[512];
static unsigned long vram_address;
static unsigned int bitmap_bytes, sprite_bytes, file_remaining;
static unsigned char opens, closes, reads, exited, key_sent, cleared, mode;
static unsigned char recent_data[512], sprite_attr[8], input_step, moved;
static unsigned char verify_failed, verify_passed;
static unsigned char read_diagnostics;

void bdos_console_putc(char value) { (void)value; }
void bdos_console_puts(const char* text) {
    if (strcmp(text, "GAME: returned to text console\n") == 0) exited = 1;
    if (strcmp(text, "VRAM mismatch at $") == 0) verify_failed = 1;
    if (strcmp(text, "; read address expected $") == 0) read_diagnostics = 1;
    if (strcmp(text, "Verify: reg/sprite-byte $") == 0) verify_failed = 1;
    if (strcmp(text, "VRAM write counter expected $") == 0) verify_failed = 1;
    if (strcmp(text, "VRAM address/increment setup failed") == 0) verify_failed = 1;
    if (strcmp(text, "Verify: assets, mode and sprite readback OK\n") == 0) verify_passed = 1;
}
static void print_hex8(unsigned char value) { (void)value; }
static void print_hex16(unsigned int value) { (void)value; }
static int get_args(char* buffer, char* argv[], int max_args) {
    (void)buffer;
    assert(max_args >= 2);
    argv[0] = (char*)"GAME";
    if (mode == 3) { argv[1] = (char*)"vbitmap.bin"; return 2; }
    if (mode >= 6) { argv[1] = (char*)"/verify"; return 2; }
    return 1;
}
static fat_status_t open_file(const char* path, unsigned char* handle) {
    if (opens == 0) {
        assert(strcmp(path, mode == 3 ? "vbitmap.bin" : "/GAMES/VBITMAP.BIN") == 0);
        file_remaining = mode == 5 ? 1024U : 38400U;
    } else {
        assert(strcmp(path, opens == 1 ? "/GAMES/GAME.SPR" : "/GAMES/GAME.PAL") == 0);
        file_remaining = opens == 1 ? 128 : 64;
    }
    *handle = ++opens;
    return FAT_OK;
}
static fat_status_t read_file(unsigned char handle, unsigned char* data,
    unsigned int size, unsigned int* count) {
    unsigned int i;
    assert(handle == opens && size == 512);
    if (mode == 4 && reads == 2) return FAT_ERR_READ;
    if (size > file_remaining) size = file_remaining;
    /* A zero first row must not conceal an all-zero upload/readback. */
    for (i = 0; i < size; i++) data[i] = i < 160 ? 0 : (unsigned char)(i - 159);
    file_remaining -= size;
    *count = size;
    reads++;
    return FAT_OK;
}
static void close_file(unsigned char handle) { assert(handle == opens); closes++; }
static void clear_console(void) {
    assert(registers[9] == 0x11 && registers[10] == 0x80 && registers[11] == 0x40);
    assert(registers[13] == 0x60 && registers[14] == 0 && registers[15] == 0x78);
    assert(palette[30] == 0xBB && palette[31] == 0x0B);
    cleared = 1;
}
static unsigned char poll_input(os_input_event_t* event) {
    if (key_sent || (mode == 2 ? reads < 3 : closes != 3)) return 0;
    event->type = INPUT_ADAPTER_MSG_KEY_CHAR;
    event->device = 0;
    event->value_lo = mode == 0 ? 'q' : 3;
    event->value_hi = 0;
    if (mode == 11 && !moved) { event->value_lo = 'd'; return 1; }
    if (mode == 7 && input_step < 6) {
        input_step++;
        if ((input_step & 1) == 0) return 0;
        event->value_lo = input_step == 5 ? 'w' : 'd';
        return 1;
    }
    key_sent = 1;
    return 1;
}
void app_platform_vera_write_reg(unsigned char reg, unsigned char value) {
    registers[reg] = value;
    if (reg == 0) vram_address = (vram_address & 0x1FF00UL) | value;
    if (reg == 1) vram_address = (vram_address & 0x100FFUL) | ((unsigned long)value << 8);
    if (reg == 2) vram_address = (vram_address & 0xFFFFUL) | ((unsigned long)(value & 1) << 16);
    if (reg == 3) {
        if (mode == 12 && vram_address >= 0x10000UL && vram_address < 0x19600UL) vram_address++;
        assert(vram_address < 0x1C020UL || vram_address >= 0x1C040UL);
        if (vram_address >= 0x10000UL && vram_address < 0x19600UL) {
            bitmap_bytes++;
            recent_data[(unsigned int)vram_address & 511] = value;
        }
        if (vram_address >= 0x1C100UL && vram_address < 0x1C180UL) {
            sprite_bytes++;
            recent_data[(unsigned int)vram_address & 511] = value;
        }
        if (vram_address >= 0x1FC00UL && vram_address < 0x1FC08UL) {
            sprite_attr[(unsigned char)vram_address & 7] = value;
            if (vram_address == 0x1FC07UL && sprite_attr[6] != 0) {
                assert(value == 0x51 && sprite_attr[0] == 8 && sprite_attr[1] == 14);
                if (sprite_attr[2] == 160 && sprite_attr[4] == 108) moved = 1;
                if (mode == 11 && sprite_attr[2] == 184 && sprite_attr[4] == 112) moved = 1;
            }
        }
        if (vram_address >= 0x1FA00UL && vram_address < 0x1FC00UL)
            palette[(unsigned int)(vram_address - 0x1FA00UL)] = value;
        if (registers[2] & 0x10) vram_address++;
    }
}
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    unsigned char value;
    if (reg == 0) return (unsigned char)vram_address;
    if (reg == 1) {
        if (mode == 13 && vram_address == 0x10000UL) return 1;
        return (unsigned char)(vram_address >> 8);
    }
    if (reg == 2) return (unsigned char)((registers[2] & 0xFE) | ((vram_address >> 16) & 1));
    if (reg != 3) {
        if (reg == 9 && mode == 15 && (registers[9] & 0x40)) return (unsigned char)(registers[9] | 0x80);
        if (reg == 9 && mode == 16 && (registers[9] & 0x40)) return (unsigned char)(registers[9] ^ 0x10);
        if (mode == 9 && reg == 10 && (registers[9] & 0x40)) return 0x20;
        return registers[reg];
    }
    if (vram_address >= 0x1FA00UL && vram_address < 0x1FC00UL)
        value = palette[(unsigned int)(vram_address - 0x1FA00UL)];
    else if (vram_address >= 0x1FC00UL && vram_address < 0x1FC08UL) {
        value = sprite_attr[(unsigned char)vram_address & 7];
        if (mode == 10 && vram_address == 0x1FC07UL) value ^= 1;
    }
    else {
        assert((vram_address >= 0x10000UL && vram_address < 0x19600UL) ||
               (vram_address >= 0x1C100UL && vram_address < 0x1C180UL));
        value = recent_data[(unsigned int)vram_address & 511];
        if (mode == 8) value ^= 1;
    }
    if ((registers[2] & 0x10) && mode != 14) vram_address++;
    return value;
}
#ifdef GAME_Z80_TEST
#undef app_platform_vera_write_reg
#undef app_platform_vera_read_reg
/* Exercise the real Z80 C backend and fastcall argument packing too. The
 * peripheral is modeled; physical IN/OUT timing still needs the board. */
void z80_io_write_asm(unsigned int packed) __z88dk_fastcall {
    assert((packed >> 8) >= 0x60 && (packed >> 8) < 0x80);
    model_vera_write_reg((unsigned char)((packed >> 8) - 0x60), (unsigned char)packed);
}
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall {
    assert(port >= 0x60 && port < 0x80);
    return model_vera_read_reg((unsigned char)(port - 0x60));
}
void system_main(void) {
    mode = *((volatile unsigned char*)0xF000);
#else
int main(int argc, char** argv) {
    assert(argc == 2);
    if (strcmp(argv[1], "q") == 0) mode = 0;
    else if (strcmp(argv[1], "ctrl-c") == 0) mode = 1;
    else if (strcmp(argv[1], "loading") == 0) mode = 2;
    else if (strcmp(argv[1], "relative") == 0) mode = 3;
    else if (strcmp(argv[1], "read-error") == 0) mode = 4;
    else if (strcmp(argv[1], "short-file") == 0) mode = 5;
    else if (strcmp(argv[1], "verify") == 0) mode = 6;
    else if (strcmp(argv[1], "movement") == 0) mode = 7;
    else if (strcmp(argv[1], "mismatch") == 0) mode = 8;
    else if (strcmp(argv[1], "mode-mismatch") == 0) mode = 9;
    else if (strcmp(argv[1], "sprite-mismatch") == 0) mode = 10;
    else if (strcmp(argv[1], "flood") == 0) mode = 11;
    else if (strcmp(argv[1], "counter-mismatch") == 0) mode = 12;
    else if (strcmp(argv[1], "address-mismatch") == 0) mode = 13;
    else if (strcmp(argv[1], "read-counter-stall") == 0) mode = 14;
    else if (strcmp(argv[1], "field-bit") == 0) mode = 15;
    else { assert(strcmp(argv[1], "video-mismatch") == 0); mode = 16; }
#endif
    registers[9] = 0x11;
    registers[10] = 0x80;
    registers[11] = 0x40;
    registers[13] = 0x60;
    registers[15] = 0x78;
    palette[30] = 0xBB; palette[31] = 0x0B;
    os->get_args = get_args;
    os->file_open_read = open_file;
    os->file_read = read_file;
    os->file_close = close_file;
    os->input_poll = poll_input;
    os->vera_clear = clear_console;
    os->console_put_hex8 = print_hex8;
    os->console_put_hex16 = print_hex16;
    transient_main();
    assert(cleared && exited && closes == opens);
    if (mode < 4) assert(key_sent);
    if (mode == 2) assert(opens == 1 && bitmap_bytes == 1536 && sprite_bytes == 0);
    else if (mode == 4 || mode == 5) assert(opens == 1 && bitmap_bytes == 1024 && sprite_bytes == 0);
    else if (mode == 8) assert(opens == 1 && bitmap_bytes == 512 && sprite_bytes == 0 && verify_failed);
    else if (mode == 12) assert(opens == 1 && bitmap_bytes == 512 && sprite_bytes == 0 && verify_failed);
    else if (mode == 13) assert(opens == 1 && bitmap_bytes == 0 && sprite_bytes == 0 && verify_failed);
    else assert(opens == 3 && bitmap_bytes == 38400U && sprite_bytes == 128);
    if (mode == 6 || mode == 7 || mode == 14 || mode == 15) assert(verify_passed && !verify_failed);
    if (mode == 7) assert(moved);
    if (mode == 9 || mode == 10 || mode == 16) assert(verify_failed && !verify_passed);
    if (mode == 11) assert(moved && verify_passed);
    if (mode == 8) assert(read_diagnostics == 1);
#ifdef GAME_Z80_TEST
    game_test_finished = 1;
    game_test_stop();
#else
    puts("game streaming/exit tests passed");
    return 0;
#endif
}
