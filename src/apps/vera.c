#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_control.h"
#include "app_status.h"
#include "platform.h"

#define VERA_REG_ADDR_L 0x00
#define VERA_REG_ADDR_M 0x01
#define VERA_REG_ADDR_H 0x02
#define VERA_REG_DATA0  0x03
#define VERA_REG_CTRL   0x05
#define VERA_REG_DC_VIDEO  0x09
#define VERA_REG_DC_HSTART 0x09
#define VERA_REG_DC_HSTOP  0x0A
#define VERA_REG_DC_VSTART 0x0B
#define VERA_REG_DC_VSTOP  0x0C
#define VERA_REG_DC_BORDER 0x0C
#define VERA_REG_L0_CONFIG 0x0D
#define VERA_REG_L0_MAPBASE 0x0E
#define VERA_REG_L0_TILEBASE 0x0F
#define VERA_REG_L0_HSCROLL_L 0x10
#define VERA_REG_L0_HSCROLL_H 0x11
#define VERA_REG_L0_VSCROLL_L 0x12
#define VERA_REG_L0_VSCROLL_H 0x13

#define VERA_ADDR_INC_0 0x00
#define VERA_ADDR_INC_1 0x10
#define VERA_DCSEL_0 0x00
#define VERA_DCSEL_1 0x02

#define VERA_TEXT_MAP_ADDR 0x00000UL
#define VERA_TEXT_COLUMNS 80
#define VERA_TEXT_ROWS 30
#define VERA_TEXT_STRIDE 256UL

#define VERA_PSG_ADDR 0x1F9C0UL
#define VERA_PALETTE_ADDR 0x1FA00UL
#define VERA_SPRITE_ATTR_ADDR 0x1FC00UL
#define VERA_DEMO_SPRITE_ADDR 0x1C000UL
#define VERA_CURSOR_LINE_ADDR 0x1C020UL
#define VERA_CURSOR_BOX_ADDR  0x1C040UL
#define VERA_CURSOR_SPRITE_INDEX 1
#define VERA_BITMAP_ADDR 0x10000UL
#define VERA_TILE_DATA_ADDR 0x10000UL
#define VERA_TILE_MAP_ADDR 0x18000UL

#define VERA_DC_VIDEO_SPRITES 0x40
#define VERA_DC_VIDEO_TEXT 0x11
#define VERA_L0_CONFIG_TEXT 0x60
#define VERA_L0_TILEBASE_TEXT 0x78
#define VERA_L0_CONFIG_BITMAP_4BPP 0x06
#define VERA_L0_CONFIG_TILE_4BPP_64 0x52
#define VERA_L0_MAPBASE_TILE ((unsigned char)(VERA_TILE_MAP_ADDR >> 9))
#define VERA_L0_TILEBASE_TILE ((unsigned char)((VERA_TILE_DATA_ADDR >> 9) & 0xFC))
#define VERA_LOAD_BUFFER_SIZE 512
#define VERA_LOAD_PROGRESS_CHUNKS 8
#define VERA_RESOURCE_PROGRESS_CHUNKS 8

static const unsigned char demo_sprite_8x8_4bpp[32] = {
    0x11, 0x11, 0x11, 0x11,
    0x12, 0x22, 0x22, 0x21,
    0x12, 0x33, 0x33, 0x21,
    0x12, 0x34, 0x43, 0x21,
    0x12, 0x34, 0x43, 0x21,
    0x12, 0x33, 0x33, 0x21,
    0x12, 0x22, 0x22, 0x21,
    0x11, 0x11, 0x11, 0x11
};

static const unsigned char cursor_line_8x8_4bpp[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char cursor_box_8x8_4bpp[32] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x0F,
    0xF0, 0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00, 0x0F,
    0xF0, 0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00, 0x0F,
    0xF0, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF
};

static unsigned char vera_load_buffer[VERA_LOAD_BUFFER_SIZE];

static void vera_palette_set(unsigned char index, unsigned char r, unsigned char g, unsigned char b);

static void vera_usage(void) {
    app_puts("Usage: vera <cmd> ...\n");
    app_puts("  clear | echo <text...> | goto x,y\n");
    app_puts("  status | border color | window status|inset|full|set hs,he,vs,ve\n");
    app_puts("  color fg[,bg]\n");
    app_puts("  text x,y fg[,bg] <text...> | charset | bars\n");
    app_puts("  load file addr | bitmap bars|checker|show addr\n");
    app_puts("  resource list|info id|upload id addr|release id\n");
    app_puts("  tile demo|scroll | restore\n");
    app_puts("  vram poke addr value | fill addr len value | dump addr len\n");
    app_puts("  palette set index r,g,b | bars | load file\n");
    app_puts("  sprite show x,y [addr] | move x,y [addr] | hide | bounce\n");
    app_puts("  cursor line|box x,y | attr x,y color | read x,y | off\n");
    app_puts("  psg tone freq vol | noise vol | stop\n");
}

static unsigned char parse_u8_arg(const char* arg, unsigned char* value) {
    return (unsigned char)app_parse_number_u8_arg(arg, value);
}

static unsigned char parse_u16_arg(const char* arg, unsigned int* value) {
    return (unsigned char)app_parse_number_arg(arg, value);
}

static unsigned char parse_vram_addr(const char* s, unsigned long* value) {
    unsigned long result = 0;
    unsigned char is_hex = 0;
    unsigned char digit;

    if (s == 0 || *s == '\0') {
        return 0;
    }
    if (*s == '$') {
        is_hex = 1;
        s++;
        if (*s == '\0') {
            return 0;
        }
    }
    while (*s != '\0') {
        if (is_hex) {
            if (*s >= '0' && *s <= '9') {
                digit = (unsigned char)(*s - '0');
            } else if (*s >= 'A' && *s <= 'F') {
                digit = (unsigned char)(*s - 'A' + 10);
            } else if (*s >= 'a' && *s <= 'f') {
                digit = (unsigned char)(*s - 'a' + 10);
            } else {
                return 0;
            }
            result = (result << 4) | digit;
        } else {
            if (*s < '0' || *s > '9') {
                return 0;
            }
            result = (result * 10UL) + (unsigned long)(*s - '0');
        }
        if (result > 0x1FFFFUL) {
            return 0;
        }
        s++;
    }
    *value = result;
    return 1;
}

static unsigned char parse_pair_u8(char* arg, unsigned char* first, unsigned char* second, unsigned char default_second) {
    char* comma = app_strchr(arg, ',');

    if (comma != 0) {
        *comma = '\0';
        if (!parse_u8_arg(arg, first) || !parse_u8_arg(comma + 1, second)) {
            return 0;
        }
        return 1;
    }

    if (!parse_u8_arg(arg, first)) {
        return 0;
    }
    *second = default_second;
    return 1;
}

static unsigned char parse_rgb(char* arg, unsigned char* r, unsigned char* g, unsigned char* b) {
    char* comma1;
    char* comma2;

    comma1 = app_strchr(arg, ',');
    if (comma1 == 0) {
        return 0;
    }
    *comma1 = '\0';
    comma2 = app_strchr(comma1 + 1, ',');
    if (comma2 == 0) {
        return 0;
    }
    *comma2 = '\0';
    if (!parse_u8_arg(arg, r) || !parse_u8_arg(comma1 + 1, g) || !parse_u8_arg(comma2 + 1, b)) {
        return 0;
    }
    return (unsigned char)(*r < 16 && *g < 16 && *b < 16);
}

static void vera_set_vram_addr(unsigned long address, unsigned char increment) {
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
    platform_vera_write_reg(VERA_REG_ADDR_L, (unsigned char)address);
    platform_vera_write_reg(VERA_REG_ADDR_M, (unsigned char)(address >> 8));
    platform_vera_write_reg(VERA_REG_ADDR_H,
                            (unsigned char)(increment | ((address >> 16) & 0x01)));
}

static unsigned char vera_read_dc0(unsigned char reg) {
    unsigned char value;

    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
    value = platform_vera_read_reg(reg);
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
    return value;
}

static void vera_write_dc0(unsigned char reg, unsigned char value) {
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
    platform_vera_write_reg(reg, value);
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
}

static unsigned char vera_read_dc1(unsigned char reg) {
    unsigned char value;

    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_1);
    value = platform_vera_read_reg(reg);
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
    return value;
}

static void vera_write_dc1(unsigned char reg, unsigned char value) {
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_1);
    platform_vera_write_reg(reg, value);
    platform_vera_write_reg(VERA_REG_CTRL, VERA_DCSEL_0);
}

static void vera_set_layer0_text_mode(void) {
    vera_write_dc0(VERA_REG_DC_VIDEO, VERA_DC_VIDEO_TEXT);
    platform_vera_write_reg(VERA_REG_L0_CONFIG, VERA_L0_CONFIG_TEXT);
    platform_vera_write_reg(VERA_REG_L0_MAPBASE, 0x00);
    platform_vera_write_reg(VERA_REG_L0_TILEBASE, VERA_L0_TILEBASE_TEXT);
    platform_vera_write_reg(VERA_REG_L0_HSCROLL_L, 0x00);
    platform_vera_write_reg(VERA_REG_L0_HSCROLL_H, 0x00);
    platform_vera_write_reg(VERA_REG_L0_VSCROLL_L, 0x00);
    platform_vera_write_reg(VERA_REG_L0_VSCROLL_H, 0x00);
    vera_palette_set(0, 0, 0, 0);
    /* Match the boot console's soft white ($BBB), not full-bright $FFF. */
    vera_palette_set(15, 11, 11, 11);
}

static void vera_set_layer0_scroll(unsigned int x, unsigned int y) {
    platform_vera_write_reg(VERA_REG_L0_HSCROLL_L, (unsigned char)x);
    platform_vera_write_reg(VERA_REG_L0_HSCROLL_H, (unsigned char)(x >> 8));
    platform_vera_write_reg(VERA_REG_L0_VSCROLL_L, (unsigned char)y);
    platform_vera_write_reg(VERA_REG_L0_VSCROLL_H, (unsigned char)(y >> 8));
}

static void vera_vram_write(unsigned long address, unsigned char value) {
    vera_set_vram_addr(address, VERA_ADDR_INC_0);
    platform_vera_write_reg(VERA_REG_DATA0, value);
}

static unsigned char vera_vram_read(unsigned long address) {
    vera_set_vram_addr(address, VERA_ADDR_INC_0);
    return platform_vera_read_reg(VERA_REG_DATA0);
}

static void vera_vram_write_seq(unsigned long address, const unsigned char* data, unsigned int length) {
    unsigned int i;

    vera_set_vram_addr(address, VERA_ADDR_INC_1);
    for (i = 0; i < length; i++) {
        platform_vera_write_reg(VERA_REG_DATA0, data[i]);
    }
}

static unsigned char vera_load_file_to_vram(const char* filename, unsigned long address) {
    fat_status_t status;
    unsigned char handle;
    unsigned int bytes_read;
    unsigned char chunk_count = 0;
    unsigned char wrote_any = 0;

    status = app_file_open_read(filename, &handle);
    if (status != FAT_OK) {
        app_print_fat_error("VERA", filename, status);
        return 0;
    }

    do {
        if (app_control_poll_abort()) {
            app_file_close(handle);
            app_puts("\nVERA: aborted (partial VRAM retained)\n");
            return 0;
        }
        status = app_file_read(handle, vera_load_buffer, sizeof(vera_load_buffer), &bytes_read);
        if (status != FAT_OK) {
            app_file_close(handle);
            app_print_fat_error("VERA", filename, status);
            return 0;
        }
        if (bytes_read != 0) {
            if (address > 0x1FFFFUL || ((unsigned long)bytes_read - 1UL) > (0x1FFFFUL - address)) {
                app_file_close(handle);
                app_puts("VERA: ");
                app_puts(filename);
                app_puts(" too large\n");
                return 0;
            }
            vera_set_vram_addr(address, VERA_ADDR_INC_1);
            platform_vera_write_data0_seq(vera_load_buffer, bytes_read);
            wrote_any = 1;
            address += (unsigned long)bytes_read;
            chunk_count++;
            if (chunk_count >= VERA_LOAD_PROGRESS_CHUNKS) {
                app_putc('.');
                chunk_count = 0;
            }
        }
    } while (bytes_read != 0);

    app_file_close(handle);
    if (wrote_any) {
        app_putc('\n');
    }
    return 1;
}

static void vera_write_text_cell(unsigned char x, unsigned char y, unsigned char ch, unsigned char color) {
    unsigned long address;

    if (x >= VERA_TEXT_COLUMNS || y >= VERA_TEXT_ROWS) {
        return;
    }
    address = VERA_TEXT_MAP_ADDR + ((unsigned long)y * VERA_TEXT_STRIDE) + ((unsigned long)x * 2UL);
    vera_set_vram_addr(address, VERA_ADDR_INC_1);
    platform_vera_write_reg(VERA_REG_DATA0, ch);
    platform_vera_write_reg(VERA_REG_DATA0, color);
}

static void vera_write_text(unsigned char x, unsigned char y, unsigned char color, const char* text) {
    while (*text != '\0' && x < VERA_TEXT_COLUMNS) {
        vera_write_text_cell(x, y, (unsigned char)*text, color);
        x++;
        text++;
    }
}

static void vera_print_hex8(unsigned char value) {
    app_put_hex8(value);
}

static void vera_print_vram_addr(unsigned long value) {
    app_putc('$');
    app_put_hex8((unsigned char)(value >> 16));
    app_put_hex16((unsigned int)value);
}

static void vera_cmd_status(void) {
    app_puts("VERA DC_VIDEO=$");
    vera_print_hex8(vera_read_dc0(VERA_REG_DC_VIDEO));
    app_puts(" BORDER=$");
    vera_print_hex8(vera_read_dc0(VERA_REG_DC_BORDER));
    app_puts(" L0CFG=$");
    vera_print_hex8(platform_vera_read_reg(VERA_REG_L0_CONFIG));
    app_puts(" L0MAP=$");
    vera_print_hex8(platform_vera_read_reg(VERA_REG_L0_MAPBASE));
    app_puts(" L0TILE=$");
    vera_print_hex8(platform_vera_read_reg(VERA_REG_L0_TILEBASE));
    app_putc('\n');
    app_puts("WINDOW H=$");
    vera_print_hex8(vera_read_dc1(VERA_REG_DC_HSTART));
    app_puts("..$");
    vera_print_hex8(vera_read_dc1(VERA_REG_DC_HSTOP));
    app_puts(" V=$");
    vera_print_hex8(vera_read_dc1(VERA_REG_DC_VSTART));
    app_puts("..$");
    vera_print_hex8(vera_read_dc1(VERA_REG_DC_VSTOP));
    app_putc('\n');
}

static void vera_cmd_echo(int argc, char* argv[]) {
    int i;
    const char* p;

    for (i = 2; i < argc; i++) {
        if (i > 2) {
            app_vera_putc(' ');
        }
        p = argv[i];
        while (*p != '\0') {
            if (*p == '\\') {
                p++;
                if (*p == '\0') {
                    app_vera_putc('\\');
                    break;
                }
                if (*p == 'n') {
                    app_vera_putc('\n');
                } else if (*p == 'r') {
                    app_vera_putc('\r');
                } else if (*p == 't') {
                    app_vera_putc('\t');
                } else {
                    app_vera_putc('\\');
                    app_vera_putc(*p);
                }
            } else {
                app_vera_putc(*p);
            }
            p++;
        }
    }
    app_vera_putc('\n');
}

static void vera_cmd_color(char* arg) {
    unsigned char fg;
    unsigned char bg;
    unsigned char color;
    unsigned char x;
    unsigned char y;
    unsigned long address;
    unsigned char ch;

    if (!parse_pair_u8(arg, &fg, &bg, 0) || fg > 15 || bg > 15) {
        app_puts("Usage: vera color fg[,bg]\n");
        return;
    }
    color = (unsigned char)((bg << 4) | fg);
    for (y = 0; y < VERA_TEXT_ROWS; y++) {
        for (x = 0; x < VERA_TEXT_COLUMNS; x++) {
            address = VERA_TEXT_MAP_ADDR + ((unsigned long)y * VERA_TEXT_STRIDE) + ((unsigned long)x * 2UL);
            ch = vera_vram_read(address);
            vera_set_vram_addr(address, VERA_ADDR_INC_1);
            platform_vera_write_reg(VERA_REG_DATA0, ch);
            platform_vera_write_reg(VERA_REG_DATA0, color);
        }
    }
}

static void vera_set_window(unsigned char hstart,
                            unsigned char hstop,
                            unsigned char vstart,
                            unsigned char vstop) {
    vera_write_dc1(VERA_REG_DC_HSTART, hstart);
    vera_write_dc1(VERA_REG_DC_HSTOP, hstop);
    vera_write_dc1(VERA_REG_DC_VSTART, vstart);
    vera_write_dc1(VERA_REG_DC_VSTOP, vstop);
}

static void vera_cmd_window(int argc, char* argv[]) {
    unsigned char hstart;
    unsigned char hstop;
    unsigned char vstart;
    unsigned char vstop;
    char* p;
    char* comma1;
    char* comma2;
    char* comma3;

    if (argc != 3 && argc != 4) {
        app_puts("Usage: vera window status|inset|full|set hs,he,vs,ve\n");
        return;
    }

    if (argc == 3 && app_strcmp(argv[2], "status") == 0) {
        app_puts("WINDOW H=$");
        vera_print_hex8(vera_read_dc1(VERA_REG_DC_HSTART));
        app_puts("..$");
        vera_print_hex8(vera_read_dc1(VERA_REG_DC_HSTOP));
        app_puts(" V=$");
        vera_print_hex8(vera_read_dc1(VERA_REG_DC_VSTART));
        app_puts("..$");
        vera_print_hex8(vera_read_dc1(VERA_REG_DC_VSTOP));
        app_putc('\n');
        return;
    }

    if (argc == 3 && app_strcmp(argv[2], "inset") == 0) {
        vera_set_window(16, 144, 16, 224);
        return;
    }

    if (argc == 3 && app_strcmp(argv[2], "full") == 0) {
        vera_set_window(0, 160, 0, 240);
        return;
    }

    if (argc == 3 || app_strcmp(argv[2], "set") == 0) {
        p = (argc == 3) ? argv[2] : argv[3];
        comma1 = app_strchr(p, ',');
        if (comma1 != 0) {
            *comma1 = '\0';
            comma2 = app_strchr(comma1 + 1, ',');
            if (comma2 != 0) {
                *comma2 = '\0';
                comma3 = app_strchr(comma2 + 1, ',');
                if (comma3 != 0) {
                    *comma3 = '\0';
                    if (parse_u8_arg(p, &hstart) &&
                        parse_u8_arg(comma1 + 1, &hstop) &&
                        parse_u8_arg(comma2 + 1, &vstart) &&
                        parse_u8_arg(comma3 + 1, &vstop)) {
                        vera_set_window(hstart, hstop, vstart, vstop);
                        return;
                    }
                }
            }
        }
    }

    app_puts("Usage: vera window status|inset|full|set hs,he,vs,ve\n");
}

static void vera_cmd_text(int argc, char* argv[]) {
    unsigned char x;
    unsigned char y;
    unsigned char fg;
    unsigned char bg;
    unsigned char color;
    int i;

    if (argc < 5 || !parse_pair_u8(argv[2], &x, &y, 0) ||
        !parse_pair_u8(argv[3], &fg, &bg, 0) || fg > 15 || bg > 15) {
        app_puts("Usage: vera text x,y fg[,bg] <text...>\n");
        return;
    }
    color = (unsigned char)((bg << 4) | fg);
    for (i = 4; i < argc; i++) {
        if (i > 4 && x < VERA_TEXT_COLUMNS) {
            vera_write_text_cell(x++, y, ' ', color);
        }
        vera_write_text(x, y, color, argv[i]);
        x = (unsigned char)(x + app_strlen(argv[i]));
    }
}

static void vera_cmd_bars(void) {
    unsigned char y;
    unsigned char x;
    unsigned char color;

    for (y = 0; y < VERA_TEXT_ROWS; y++) {
        color = (unsigned char)(((y & 0x0F) << 4) | 0x0F);
        for (x = 0; x < VERA_TEXT_COLUMNS; x++) {
            vera_write_text_cell(x, y, ' ', color);
        }
    }
}

static void vera_cmd_charset(void) {
    unsigned char row;
    unsigned char col;
    unsigned char ch = 0;

    app_vera_clear();
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 16; col++) {
            vera_write_text_cell((unsigned char)(col * 2), row, ch, (unsigned char)((row << 4) | col));
            ch++;
        }
    }
}

static void vera_bitmap_mode(unsigned long address) {
    vera_write_dc0(VERA_REG_DC_VIDEO, VERA_DC_VIDEO_TEXT);
    platform_vera_write_reg(VERA_REG_L0_CONFIG, VERA_L0_CONFIG_BITMAP_4BPP);
    platform_vera_write_reg(VERA_REG_L0_MAPBASE, 0x00);
    platform_vera_write_reg(VERA_REG_L0_TILEBASE, (unsigned char)((address >> 9) & 0xFC));
    platform_vera_write_reg(VERA_REG_L0_HSCROLL_L, 0x00);
    platform_vera_write_reg(VERA_REG_L0_HSCROLL_H, 0x00);
    platform_vera_write_reg(VERA_REG_L0_VSCROLL_L, 0x00);
    platform_vera_write_reg(VERA_REG_L0_VSCROLL_H, 0x00);
}

static void vera_cmd_bitmap(int argc, char* argv[]) {
    unsigned long address;
    unsigned char row;
    unsigned char col;
    unsigned char color;
    unsigned char value;

    if (argc < 3) {
        app_puts("Usage: vera bitmap bars|checker|show addr\n");
        return;
    }

    if (app_strcmp(argv[2], "bars") == 0) {
        if (argc != 3) {
            app_puts("Usage: vera bitmap bars\n");
            return;
        }
        vera_set_vram_addr(VERA_BITMAP_ADDR, VERA_ADDR_INC_1);
        for (row = 0; row < 240; row++) {
            for (col = 0; col < 160; col++) {
                color = (unsigned char)((col >> 3) & 0x0F);
                value = (unsigned char)((color << 4) | color);
                platform_vera_write_reg(VERA_REG_DATA0, value);
            }
        }
        vera_bitmap_mode(VERA_BITMAP_ADDR);
        return;
    }

    if (app_strcmp(argv[2], "checker") == 0) {
        if (argc != 3) {
            app_puts("Usage: vera bitmap checker\n");
            return;
        }
        vera_set_vram_addr(VERA_BITMAP_ADDR, VERA_ADDR_INC_1);
        for (row = 0; row < 240; row++) {
            for (col = 0; col < 160; col++) {
                color = (unsigned char)((((row >> 4) ^ (col >> 3)) & 0x01) ? 0x0F : 0x04);
                value = (unsigned char)((color << 4) | color);
                platform_vera_write_reg(VERA_REG_DATA0, value);
            }
        }
        vera_bitmap_mode(VERA_BITMAP_ADDR);
        return;
    }

    if (app_strcmp(argv[2], "show") == 0) {
        if (argc != 4 || !parse_vram_addr(argv[3], &address)) {
            app_puts("Usage: vera bitmap show addr\n");
            return;
        }
        vera_bitmap_mode(address);
        return;
    }

    app_puts("Usage: vera bitmap bars|checker|show addr\n");
}

static void vera_tile_mode(void) {
    vera_write_dc0(VERA_REG_DC_VIDEO, VERA_DC_VIDEO_TEXT);
    platform_vera_write_reg(VERA_REG_L0_CONFIG, VERA_L0_CONFIG_TILE_4BPP_64);
    platform_vera_write_reg(VERA_REG_L0_MAPBASE, VERA_L0_MAPBASE_TILE);
    platform_vera_write_reg(VERA_REG_L0_TILEBASE, VERA_L0_TILEBASE_TILE);
    vera_set_layer0_scroll(0, 0);
}

static void vera_upload_demo_tiles(void) {
    unsigned char tile;
    unsigned char row;
    unsigned char colpair;
    unsigned char base;
    unsigned char left;
    unsigned char right;

    vera_set_vram_addr(VERA_TILE_DATA_ADDR, VERA_ADDR_INC_1);
    for (tile = 0; tile < 8; tile++) {
        base = (unsigned char)(tile + 1);
        for (row = 0; row < 8; row++) {
            for (colpair = 0; colpair < 4; colpair++) {
                left = (unsigned char)((((row >> 1) ^ colpair ^ tile) & 0x01) ? base : 15);
                right = (unsigned char)((((row >> 1) ^ colpair ^ tile) & 0x01) ? 15 : base);
                platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)((left << 4) | right));
            }
        }
    }
}

static void vera_fill_demo_tilemap(void) {
    unsigned char row;
    unsigned char col;
    unsigned char tile;
    unsigned char attr;

    vera_set_vram_addr(VERA_TILE_MAP_ADDR, VERA_ADDR_INC_1);
    for (row = 0; row < 64; row++) {
        for (col = 0; col < 64; col++) {
            tile = (unsigned char)((row + col) & 0x07);
            attr = (unsigned char)(((row + (col >> 1)) & 0x0F) << 4);
            platform_vera_write_reg(VERA_REG_DATA0, tile);
            platform_vera_write_reg(VERA_REG_DATA0, attr);
        }
    }
}

static void vera_cmd_tile(int argc, char* argv[]) {
    unsigned int i;
    volatile unsigned int delay;

    if (argc != 3) {
        app_puts("Usage: vera tile demo|scroll\n");
        return;
    }

    if (app_strcmp(argv[2], "demo") == 0 || app_strcmp(argv[2], "scroll") == 0) {
        vera_upload_demo_tiles();
        vera_fill_demo_tilemap();
        vera_tile_mode();
        if (app_strcmp(argv[2], "scroll") == 0) {
            for (i = 0; i < 192; i++) {
                vera_set_layer0_scroll(i, (unsigned int)(i >> 1));
                for (delay = 0; delay < 500U; delay++) {
                }
            }
        }
        return;
    }

    app_puts("Usage: vera tile demo|scroll\n");
}

static void vera_cmd_vram(int argc, char* argv[]) {
    unsigned long address;
    unsigned int length;
    unsigned char value;
    unsigned int i;

    if (argc < 5) {
        app_puts("Usage: vera vram poke addr value | fill addr len value | dump addr len\n");
        return;
    }
    if (app_strcmp(argv[2], "poke") == 0) {
        if (argc != 5 || !parse_vram_addr(argv[3], &address) || !parse_u8_arg(argv[4], &value)) {
            app_puts("Usage: vera vram poke addr value\n");
            return;
        }
        vera_vram_write(address, value);
        return;
    }
    if (app_strcmp(argv[2], "fill") == 0) {
        if (argc != 6 || !parse_vram_addr(argv[3], &address) ||
            !parse_u16_arg(argv[4], &length) || !parse_u8_arg(argv[5], &value)) {
            app_puts("Usage: vera vram fill addr len value\n");
            return;
        }
        vera_set_vram_addr(address, VERA_ADDR_INC_1);
        for (i = 0; i < length; i++) {
            platform_vera_write_reg(VERA_REG_DATA0, value);
        }
        return;
    }
    if (app_strcmp(argv[2], "dump") == 0) {
        if (argc != 5 || !parse_vram_addr(argv[3], &address) || !parse_u16_arg(argv[4], &length)) {
            app_puts("Usage: vera vram dump addr len\n");
            return;
        }
        for (i = 0; i < length; i++) {
            if ((i & 0x0F) == 0) {
                if (i != 0) {
                    app_putc('\n');
                }
                vera_print_vram_addr(address + i);
                app_puts(": ");
            }
            vera_print_hex8(vera_vram_read(address + i));
            app_putc(' ');
        }
        app_putc('\n');
        return;
    }
    app_puts("ERR: unknown vram command\n");
}

static void vera_cmd_load(int argc, char* argv[]) {
    unsigned long address;

    if (argc != 4 || !parse_vram_addr(argv[3], &address)) {
        app_puts("Usage: vera load file addr\n");
        return;
    }
    if (vera_load_file_to_vram(argv[2], address)) {
        app_puts("OK\n");
    }
}

static void vera_resource_print(const memory_bank_object_info_t* object) {
    unsigned char i;

    app_puts("object $");
    app_put_hex8(object->id);
    app_puts(" ");
    app_puts(object->name);
    app_puts(" ");
    app_put_dec16(object->size);
    app_puts(" bytes banks");
    for (i = 0; i < object->bank_count; i++) {
        app_puts(" $");
        app_put_hex8(object->banks[i]);
    }
    app_putc('\n');
}

static unsigned char vera_resource_get(const char* arg, memory_bank_object_info_t* object) {
    unsigned char id;
    unsigned char status;

    if (!parse_u8_arg(arg, &id)) {
        app_puts("VERA: bad resource id\n");
        return 0;
    }
    status = app_mem_bank_object_get(id, object);
    if (status != MEMORY_BANK_OK) {
        app_puts("VERA: resource missing\n");
        return 0;
    }
    return 1;
}

static unsigned char vera_resource_upload(const memory_bank_object_info_t* object,
                                          unsigned long address) {
#if defined(_Z80)
    /* Static app BSS is in the bank window; object reads need flat stack space. */
    unsigned char resource_buffer[256];
#endif
    unsigned int offset = 0;
    unsigned int bytes_read;
    unsigned int chunk;
    unsigned char status;
    unsigned char chunk_count = 0;

    if (object->size == 0) {
        return 1;
    }
    if (address > 0x1FFFFUL || ((unsigned long)object->size - 1UL) > (0x1FFFFUL - address)) {
        app_puts("VERA: resource too large for VRAM\n");
        return 0;
    }

    app_puts("Uploading ");
    app_puts(object->name);
    app_puts(" ");
    while (offset < object->size) {
        if (app_control_poll_abort()) {
            app_puts("\nVERA: aborted (partial VRAM retained)\n");
            return 0;
        }
        chunk = (unsigned int)(object->size - offset);
        if (chunk > 256U) {
            chunk = 256U;
        }
        status = app_mem_bank_object_read(object->id,
                                          offset,
#if defined(_Z80)
                                          resource_buffer,
#else
                                          vera_load_buffer,
#endif
                                          chunk,
                                          &bytes_read);
        if (status != MEMORY_BANK_OK || bytes_read == 0) {
            app_puts("\nVERA: resource read failed\n");
            return 0;
        }
        vera_set_vram_addr(address, VERA_ADDR_INC_1);
        platform_vera_write_data0_seq(
#if defined(_Z80)
                                      resource_buffer,
#else
                                      vera_load_buffer,
#endif
                                      bytes_read);
        offset = (unsigned int)(offset + bytes_read);
        address += (unsigned long)bytes_read;
        chunk_count++;
        if (chunk_count >= VERA_RESOURCE_PROGRESS_CHUNKS) {
            app_putc('.');
            chunk_count = 0;
        }
    }
    app_putc('\n');
    return 1;
}

static void vera_cmd_resource(int argc, char* argv[]) {
    memory_bank_object_info_t object;
    unsigned char id;
    unsigned char status;
    unsigned long address;

    if (argc < 3) {
        app_puts("Usage: vera resource list|info id|upload id addr|release id\n");
        return;
    }
    if (app_strcmp(argv[2], "list") == 0) {
        if (argc != 3) {
            app_puts("Usage: vera resource list\n");
            return;
        }
        for (id = 0; id < MEMORY_BANK_OBJECT_MAX; id++) {
            if (app_mem_bank_object_get(id, &object) == MEMORY_BANK_OK) {
                vera_resource_print(&object);
            }
        }
        return;
    }
    if (app_strcmp(argv[2], "info") == 0) {
        if (argc != 4 || !vera_resource_get(argv[3], &object)) {
            return;
        }
        vera_resource_print(&object);
        return;
    }
    if (app_strcmp(argv[2], "upload") == 0) {
        if (argc != 5 || !vera_resource_get(argv[3], &object) ||
            !parse_vram_addr(argv[4], &address)) {
            app_puts("Usage: vera resource upload id addr\n");
            return;
        }
        if (vera_resource_upload(&object, address)) {
            app_puts("OK\n");
        }
        return;
    }
    if (app_strcmp(argv[2], "release") == 0) {
        if (argc != 4 || !parse_u8_arg(argv[3], &id)) {
            app_puts("Usage: vera resource release id\n");
            return;
        }
        status = app_mem_bank_object_release(id);
        if (status != MEMORY_BANK_OK) {
            app_puts("VERA: resource missing\n");
            return;
        }
        app_puts("OK\n");
        return;
    }
    app_puts("Usage: vera resource list|info id|upload id addr|release id\n");
}

static void vera_palette_set(unsigned char index, unsigned char r, unsigned char g, unsigned char b) {
    unsigned long address = VERA_PALETTE_ADDR + ((unsigned long)index * 2UL);

    vera_set_vram_addr(address, VERA_ADDR_INC_1);
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)((g << 4) | b));
    platform_vera_write_reg(VERA_REG_DATA0, r);
}

static void vera_cmd_palette(int argc, char* argv[]) {
    unsigned char index;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char i;

    if (argc < 3) {
        app_puts("Usage: vera palette set index r,g,b | bars\n");
        return;
    }
    if (app_strcmp(argv[2], "set") == 0) {
        if (argc != 5 || !parse_u8_arg(argv[3], &index) || !parse_rgb(argv[4], &r, &g, &b)) {
            app_puts("Usage: vera palette set index r,g,b\n");
            return;
        }
        vera_palette_set(index, r, g, b);
        return;
    }
    if (app_strcmp(argv[2], "bars") == 0) {
        for (i = 0; i < 16; i++) {
            vera_palette_set(i, i, (unsigned char)(15 - i), (unsigned char)(i >> 1));
        }
        vera_cmd_bars();
        return;
    }
    if (app_strcmp(argv[2], "load") == 0) {
        if (argc != 4) {
            app_puts("Usage: vera palette load file\n");
            return;
        }
        if (vera_load_file_to_vram(argv[3], VERA_PALETTE_ADDR)) {
            app_puts("OK\n");
        }
        return;
    }
    app_puts("ERR: unknown palette command\n");
}

static void vera_sprite_write_attr(unsigned char index,
                                   unsigned long image_addr,
                                   unsigned int x,
                                   unsigned int y,
                                   unsigned char enabled) {
    unsigned long attr_addr = VERA_SPRITE_ATTR_ADDR + ((unsigned long)index * 8UL);
    unsigned char byte0;
    unsigned char byte1;

    byte0 = (unsigned char)(image_addr >> 5);
    byte1 = (unsigned char)((image_addr >> 13) & 0x0F);
    vera_set_vram_addr(attr_addr, VERA_ADDR_INC_1);
    platform_vera_write_reg(VERA_REG_DATA0, byte0);
    platform_vera_write_reg(VERA_REG_DATA0, byte1);
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)x);
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)(x >> 8));
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)y);
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)(y >> 8));
    platform_vera_write_reg(VERA_REG_DATA0, enabled ? 0x0C : 0x00);
    platform_vera_write_reg(VERA_REG_DATA0, 0x00);
}

static void vera_sprite_enable(void) {
    unsigned char video;

    video = vera_read_dc0(VERA_REG_DC_VIDEO);
    vera_write_dc0(VERA_REG_DC_VIDEO, (unsigned char)(video | VERA_DC_VIDEO_SPRITES));
}

static void vera_sprite_init_demo(void) {
    vera_vram_write_seq(VERA_DEMO_SPRITE_ADDR, demo_sprite_8x8_4bpp, sizeof(demo_sprite_8x8_4bpp));
    vera_sprite_enable();
}

static unsigned long vera_text_cell_addr(unsigned char x, unsigned char y) {
    return VERA_TEXT_MAP_ADDR + ((unsigned long)y * VERA_TEXT_STRIDE) +
           ((unsigned long)x * 2UL);
}

static void vera_cmd_cursor(int argc, char* argv[]) {
    unsigned char x;
    unsigned char y;
    unsigned char value;
    unsigned char ch;
    unsigned long address;

    if (argc < 3) {
        app_puts("Usage: vera cursor line|box x,y | attr x,y color | read x,y | off\n");
        return;
    }
    if (app_strcmp(argv[2], "off") == 0) {
        if (argc != 3) {
            app_puts("Usage: vera cursor off\n");
            return;
        }
        vera_sprite_write_attr(VERA_CURSOR_SPRITE_INDEX, VERA_CURSOR_LINE_ADDR, 0, 0, 0);
        return;
    }
    if ((app_strcmp(argv[2], "line") == 0 || app_strcmp(argv[2], "box") == 0) &&
        argc == 4 && parse_pair_u8(argv[3], &x, &y, 0) &&
        x < VERA_TEXT_COLUMNS && y < VERA_TEXT_ROWS) {
        unsigned long image_addr = app_strcmp(argv[2], "line") == 0 ?
                                   VERA_CURSOR_LINE_ADDR : VERA_CURSOR_BOX_ADDR;

        if (image_addr == VERA_CURSOR_LINE_ADDR) {
            vera_vram_write_seq(image_addr, cursor_line_8x8_4bpp,
                                sizeof(cursor_line_8x8_4bpp));
        } else {
            vera_vram_write_seq(image_addr, cursor_box_8x8_4bpp,
                                sizeof(cursor_box_8x8_4bpp));
        }
        vera_sprite_enable();
        vera_sprite_write_attr(VERA_CURSOR_SPRITE_INDEX, image_addr,
                               (unsigned int)x << 3, (unsigned int)y << 3, 1);
        return;
    }
    if (app_strcmp(argv[2], "attr") == 0 && argc == 5 &&
        parse_pair_u8(argv[3], &x, &y, 0) && parse_u8_arg(argv[4], &value) &&
        x < VERA_TEXT_COLUMNS && y < VERA_TEXT_ROWS) {
        address = vera_text_cell_addr(x, y);
        ch = vera_vram_read(address);
        vera_write_text_cell(x, y, ch, value);
        return;
    }
    if (app_strcmp(argv[2], "read") == 0 && argc == 4 &&
        parse_pair_u8(argv[3], &x, &y, 0) && x < VERA_TEXT_COLUMNS && y < VERA_TEXT_ROWS) {
        address = vera_text_cell_addr(x, y);
        ch = vera_vram_read(address);
        value = vera_vram_read(address + 1UL);
        app_puts("cell ");
        app_put_hex8(x);
        app_putc(',');
        app_put_hex8(y);
        app_puts(" char $");
        app_put_hex8(ch);
        app_puts(" color $");
        app_put_hex8(value);
        app_putc('\n');
        return;
    }
    app_puts("Usage: vera cursor line|box x,y | attr x,y color | read x,y | off\n");
}

static void vera_cmd_sprite(int argc, char* argv[]) {
    unsigned long image_addr = VERA_DEMO_SPRITE_ADDR;
    unsigned char x8;
    unsigned char y8;
    unsigned int x;
    unsigned int y;
    unsigned int i;
    volatile unsigned int delay;

    if (argc < 3) {
        app_puts("Usage: vera sprite show x,y [addr] | move x,y [addr] | hide | bounce\n");
        return;
    }
    if (app_strcmp(argv[2], "hide") == 0) {
        vera_sprite_write_attr(0, VERA_DEMO_SPRITE_ADDR, 0, 0, 0);
        return;
    }
    if (app_strcmp(argv[2], "show") == 0 || app_strcmp(argv[2], "move") == 0) {
        if ((argc != 4 && argc != 5) || !parse_pair_u8(argv[3], &x8, &y8, 0)) {
            app_puts("Usage: vera sprite show x,y [addr]\n");
            return;
        }
        if (argc == 5 && !parse_vram_addr(argv[4], &image_addr)) {
            app_puts("Usage: vera sprite show x,y [addr]\n");
            return;
        }
        if (argc == 4) {
            vera_sprite_init_demo();
        } else {
            vera_sprite_enable();
        }
        vera_sprite_write_attr(0, image_addr, x8, y8, 1);
        return;
    }
    if (app_strcmp(argv[2], "bounce") == 0) {
        vera_sprite_init_demo();
        y = 90;
        for (i = 0; i < 260; i++) {
            if (i < 130) {
                x = i;
            } else {
                x = (unsigned int)(260 - i);
            }
            vera_sprite_write_attr(0, VERA_DEMO_SPRITE_ADDR, x, y, 1);
            for (delay = 0; delay < 700U; delay++) {
            }
        }
        return;
    }
    app_puts("ERR: unknown sprite command\n");
}

static void vera_psg_write(unsigned char channel, unsigned int freq, unsigned char volume, unsigned char waveform) {
    unsigned long address = VERA_PSG_ADDR + ((unsigned long)channel * 4UL);

    vera_set_vram_addr(address, VERA_ADDR_INC_1);
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)freq);
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)(freq >> 8));
    platform_vera_write_reg(VERA_REG_DATA0, (unsigned char)(0xC0 | (volume & 0x3F)));
    platform_vera_write_reg(VERA_REG_DATA0, waveform);
}

static void vera_psg_stop_all(void) {
    unsigned char ch;

    for (ch = 0; ch < 16; ch++) {
        vera_psg_write(ch, 0, 0, 0);
    }
}

static void vera_cmd_psg(int argc, char* argv[]) {
    unsigned int freq;
    unsigned char volume;

    if (argc < 3) {
        app_puts("Usage: vera psg tone freq vol | noise vol | stop\n");
        return;
    }
    if (app_strcmp(argv[2], "tone") == 0) {
        if (argc != 5 || !parse_u16_arg(argv[3], &freq) || !parse_u8_arg(argv[4], &volume)) {
            app_puts("Usage: vera psg tone freq vol\n");
            return;
        }
        vera_psg_write(0, freq, volume, 0x20);
        return;
    }
    if (app_strcmp(argv[2], "noise") == 0) {
        if (argc != 4 || !parse_u8_arg(argv[3], &volume)) {
            app_puts("Usage: vera psg noise vol\n");
            return;
        }
        vera_psg_write(0, 0x0800, volume, 0xC0);
        return;
    }
    if (app_strcmp(argv[2], "stop") == 0) {
        vera_psg_stop_all();
        return;
    }
    app_puts("ERR: unknown psg command\n");
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    unsigned char x;
    unsigned char y;
    unsigned char value;

    if (argc < 2) {
        vera_usage();
        return;
    }

    if (app_strcmp(argv[1], "clear") == 0) {
        if (argc != 2) {
            app_puts("Usage: vera clear\n");
            return;
        }
        app_vera_clear();
        return;
    }
    if (app_strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            app_puts("Usage: vera echo <text...>\n");
            return;
        }
        vera_cmd_echo(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "goto") == 0) {
        if (argc != 3 || !parse_pair_u8(argv[2], &x, &y, 0)) {
            app_puts("Usage: vera goto x,y\n");
            return;
        }
        app_vera_goto(x, y);
        return;
    }
    if (app_strcmp(argv[1], "status") == 0) {
        vera_cmd_status();
        return;
    }
    if (app_strcmp(argv[1], "border") == 0) {
        if (argc != 3 || !parse_u8_arg(argv[2], &value)) {
            app_puts("Usage: vera border color\n");
            return;
        }
        vera_write_dc0(VERA_REG_DC_BORDER, value);
        return;
    }
    if (app_strcmp(argv[1], "window") == 0) {
        vera_cmd_window(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "color") == 0) {
        if (argc != 3) {
            app_puts("Usage: vera color fg[,bg]\n");
            return;
        }
        vera_cmd_color(argv[2]);
        return;
    }
    if (app_strcmp(argv[1], "text") == 0) {
        vera_cmd_text(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "bars") == 0) {
        vera_cmd_bars();
        return;
    }
    if (app_strcmp(argv[1], "charset") == 0) {
        vera_cmd_charset();
        return;
    }
    if (app_strcmp(argv[1], "bitmap") == 0) {
        vera_cmd_bitmap(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "tile") == 0) {
        vera_cmd_tile(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "restore") == 0) {
        if (argc != 2) {
            app_puts("Usage: vera restore\n");
            return;
        }
        vera_set_layer0_text_mode();
        app_vera_clear();
        return;
    }
    if (app_strcmp(argv[1], "load") == 0) {
        vera_cmd_load(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "resource") == 0) {
        vera_cmd_resource(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "vram") == 0) {
        vera_cmd_vram(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "palette") == 0) {
        vera_cmd_palette(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "sprite") == 0) {
        vera_cmd_sprite(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "cursor") == 0) {
        vera_cmd_cursor(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "psg") == 0) {
        vera_cmd_psg(argc, argv);
        return;
    }

    app_puts("ERR: unknown vera command\n");
}
