#include "driver_vera_text.h"

#if defined(JRE8BOS_ROM)
#define VERA_TEXT_WITH_ASSETS 1
#else
#define VERA_TEXT_WITH_ASSETS 0
#endif

#define VERA_REG_ADDR_L 0x00
#define VERA_REG_ADDR_M 0x01
#define VERA_REG_ADDR_H 0x02
#define VERA_REG_DATA0  0x03
#define VERA_REG_CTRL   0x05

#define VERA_REG_DC_VIDEO    0x09
#define VERA_REG_DC_HSCALE   0x0A
#define VERA_REG_DC_VSCALE   0x0B
#define VERA_REG_DC_BORDER   0x0C
#define VERA_REG_L0_CONFIG   0x0D
#define VERA_REG_L0_MAPBASE  0x0E
#define VERA_REG_L0_TILEBASE 0x0F
#define VERA_REG_L0_VSCROLL_L 0x12
#define VERA_REG_L0_VSCROLL_H 0x13

#define VERA_ADDR_INC_1 0x10

#define VERA_VRAM_PALETTE_ADDR 0x1FA00UL
#define VERA_VRAM_FONT_ADDR    0x0F000UL

#define VERA_DCSEL_0 0x00
#define VERA_DCSEL_1 0x02

#define VERA_DC_SCALE_BASE 0x80U
#define VERA_HSCALE_REFERENCE_COLUMNS 80U
#define VERA_VSCALE_REFERENCE_ROWS    60U

#define VERA_MAP_COLUMNS 128U
#define VERA_MAP_ROWS    64U
#define VERA_MAP_ROW_STRIDE_BYTES (VERA_MAP_COLUMNS * 2U)

#if VERA_TEXT_WITH_ASSETS
extern const unsigned char agfa_font_code437_8x8[2048];

/* Default palette from VERA palette_ram.mem at
 * 9e05b13db19a6ffa143d12c4458c8ce7c531bfeb, MIT (c) 2022 Frank van den Hoef.
 * Exact notice: assets/vera/LICENSE.vera; source/equality record: THIRD_PARTY.md.
 * All 512 bytes match the earlier Agfa copy; this adopts the licensed source
 * without changing colors. Keep every explicit byte: the former partial
 * initializer silently zero-filled its missing tail. The font is separate. */
static const unsigned char vera_palette_data[512] = {
    0x00,0x00,0xFF,0x0F,0x00,0x08,0xFE,0x0A,0x4C,0x0C,0xC5,0x00,0x0A,0x00,0xE7,0x0E,
    0x85,0x0D,0x40,0x06,0x77,0x0F,0x33,0x03,0x77,0x07,0xF6,0x0A,0x8F,0x00,0xBB,0x0B,
    0x00,0x00,0x11,0x01,0x22,0x02,0x33,0x03,0x44,0x04,0x55,0x05,0x66,0x06,0x77,0x07,
    0x88,0x08,0x99,0x09,0xAA,0x0A,0xBB,0x0B,0xCC,0x0C,0xDD,0x0D,0xEE,0x0E,0xFF,0x0F,
    0x11,0x02,0x33,0x04,0x44,0x06,0x66,0x08,0x88,0x0A,0x99,0x0C,0xBB,0x0F,0x11,0x02,
    0x22,0x04,0x33,0x06,0x44,0x08,0x55,0x0A,0x66,0x0C,0x77,0x0F,0x00,0x02,0x11,0x04,
    0x11,0x06,0x22,0x08,0x22,0x0A,0x33,0x0C,0x33,0x0F,0x00,0x02,0x00,0x04,0x00,0x06,
    0x00,0x08,0x00,0x0A,0x00,0x0C,0x00,0x0F,0x21,0x02,0x43,0x04,0x64,0x06,0x86,0x08,
    0xA8,0x0A,0xC9,0x0C,0xEB,0x0F,0x11,0x02,0x32,0x04,0x53,0x06,0x74,0x08,0x95,0x0A,
    0xB6,0x0C,0xD7,0x0F,0x10,0x02,0x31,0x04,0x51,0x06,0x62,0x08,0x82,0x0A,0xA3,0x0C,
    0xC3,0x0F,0x10,0x02,0x30,0x04,0x40,0x06,0x60,0x08,0x80,0x0A,0x90,0x0C,0xB0,0x0F,
    0x21,0x01,0x43,0x03,0x64,0x05,0x86,0x07,0xA8,0x09,0xC9,0x0B,0xFB,0x0D,0x21,0x01,
    0x42,0x03,0x63,0x04,0x84,0x06,0xA5,0x08,0xC6,0x09,0xF7,0x0B,0x20,0x01,0x41,0x02,
    0x61,0x04,0x82,0x05,0xA2,0x06,0xC3,0x08,0xF3,0x09,0x20,0x01,0x40,0x02,0x60,0x03,
    0x80,0x04,0xA0,0x05,0xC0,0x06,0xF0,0x07,0x21,0x01,0x43,0x03,0x65,0x04,0x86,0x06,
    0xA8,0x08,0xCA,0x09,0xFC,0x0B,0x21,0x01,0x42,0x02,0x64,0x03,0x85,0x04,0xA6,0x05,
    0xC8,0x06,0xF9,0x07,0x20,0x00,0x41,0x01,0x62,0x01,0x83,0x02,0xA4,0x02,0xC5,0x03,
    0xF6,0x03,0x20,0x00,0x41,0x00,0x61,0x00,0x82,0x00,0xA2,0x00,0xC3,0x00,0xF3,0x00,
    0x22,0x01,0x44,0x03,0x66,0x04,0x88,0x06,0xAA,0x08,0xCC,0x09,0xFF,0x0B,0x22,0x01,
    0x44,0x02,0x66,0x03,0x88,0x04,0xAA,0x05,0xCC,0x06,0xFF,0x07,0x22,0x00,0x44,0x01,
    0x66,0x01,0x88,0x02,0xAA,0x02,0xCC,0x03,0xFF,0x03,0x22,0x00,0x44,0x00,0x66,0x00,
    0x88,0x00,0xAA,0x00,0xCC,0x00,0xFF,0x00,0x12,0x01,0x34,0x03,0x56,0x04,0x68,0x06,
    0x8A,0x08,0xAC,0x09,0xCF,0x0B,0x12,0x01,0x24,0x02,0x46,0x03,0x58,0x04,0x6A,0x05,
    0x8C,0x06,0x9F,0x07,0x02,0x00,0x14,0x01,0x26,0x01,0x38,0x02,0x4A,0x02,0x5C,0x03,
    0x6F,0x03,0x02,0x00,0x14,0x00,0x16,0x00,0x28,0x00,0x2A,0x00,0x3C,0x00,0x3F,0x00,
    0x12,0x01,0x34,0x03,0x46,0x05,0x68,0x07,0x8A,0x09,0x9C,0x0B,0xBF,0x0D,0x12,0x01,
    0x24,0x03,0x36,0x04,0x48,0x06,0x5A,0x08,0x6C,0x09,0x7F,0x0B,0x02,0x01,0x14,0x02,
    0x16,0x04,0x28,0x05,0x2A,0x06,0x3C,0x08,0x3F,0x09,0x02,0x01,0x04,0x02,0x06,0x03,
    0x08,0x04,0x0A,0x05,0x0C,0x06,0x0F,0x07,0x12,0x02,0x34,0x04,0x46,0x06,0x68,0x08,
    0x8A,0x0A,0x9C,0x0C,0xBE,0x0F,0x11,0x02,0x23,0x04,0x35,0x06,0x47,0x08,0x59,0x0A,
    0x6B,0x0C,0x7D,0x0F,0x01,0x02,0x13,0x04,0x15,0x06,0x26,0x08,0x28,0x0A,0x3A,0x0C,
    0x3C,0x0F,0x01,0x02,0x03,0x04,0x04,0x06,0x06,0x08,0x08,0x0A,0x09,0x0C,0x0B,0x0F
};
#endif


#if VERA_TEXT_WITH_ASSETS
static void vera_reset_delay(void) {
    volatile unsigned int delay;

    /*
     * Setting CTRL.RESET reconfigures the VERA FPGA.  Register and VRAM
     * accesses are not reliable until that reconfiguration has settled.
     * Keep this delay on both sides of releasing reset: the first prevents
     * the release write from racing the reset request, and the second keeps
     * the display/font setup from being discarded while VERA comes back.
     */
    for (delay = 0; delay < 0x6000U; delay++) {
    }
}

static void vera_soft_reset(vera_text_driver_t* driver) {
    driver->write_register(driver->context, VERA_REG_CTRL, 0x80);
    vera_reset_delay();
    driver->write_register(driver->context, VERA_REG_CTRL, 0x00);
    vera_reset_delay();
}
#endif

static void vera_text_set_address(vera_text_driver_t* driver, unsigned long address) {
    driver->write_register(driver->context, VERA_REG_CTRL, 0x00);
    driver->write_register(driver->context, VERA_REG_ADDR_L, (unsigned char)(address & 0x00ff));
    driver->write_register(driver->context, VERA_REG_ADDR_M, (unsigned char)((address >> 8) & 0x00ff));
    driver->write_register(driver->context, VERA_REG_ADDR_H, (unsigned char)(VERA_ADDR_INC_1 | ((address >> 16) & 0x01)));
}

static unsigned long vera_text_position_to_address(const vera_text_driver_t* driver,
                                                   unsigned char x,
                                                   unsigned char y) {
    unsigned int col;
    unsigned int row;

    col = (unsigned int)x;
    row = (unsigned int)y;

    if (driver->columns != 0 && col >= (unsigned int)driver->columns) {
        col = (unsigned int)driver->columns - 1U;
    }

    if (driver->rows != 0 && row >= (unsigned int)driver->rows) {
        row = (unsigned int)driver->rows - 1U;
    }

    row += (unsigned int)driver->scroll_row;
    if (row >= VERA_MAP_ROWS) {
        row -= VERA_MAP_ROWS;
    }

    return (unsigned long)(driver->map_base + (((unsigned long)row * (unsigned long)VERA_MAP_ROW_STRIDE_BYTES) + ((unsigned long)col << 1)));
}

static unsigned long vera_text_physical_row_to_address(const vera_text_driver_t* driver,
                                                       unsigned char x,
                                                       unsigned char row) {
    unsigned int col = (unsigned int)x;

    if (driver->columns != 0 && col >= (unsigned int)driver->columns) {
        col = (unsigned int)driver->columns - 1U;
    }

    if (row >= VERA_MAP_ROWS) {
        row = 0;
    }

    return (unsigned long)(driver->map_base + (((unsigned long)row * (unsigned long)VERA_MAP_ROW_STRIDE_BYTES) + ((unsigned long)col << 1)));
}

static void vera_text_write_cell(vera_text_driver_t* driver,
                                 unsigned char x,
                                 unsigned char y,
                                 unsigned char c,
                                 unsigned char color) {
    vera_text_set_address(driver, vera_text_position_to_address(driver, x, y));
    driver->write_register(driver->context, VERA_REG_DATA0, c);
    driver->write_register(driver->context, VERA_REG_DATA0, color);
}

static void vera_text_blank_physical_row(vera_text_driver_t* driver, unsigned char row) {
    unsigned int i;

    vera_text_set_address(driver, vera_text_physical_row_to_address(driver, 0, row));
    for (i = 0; i < (unsigned int)driver->columns; i++) {
        driver->write_register(driver->context, VERA_REG_DATA0, ' ');
        driver->write_register(driver->context, VERA_REG_DATA0, driver->default_color);
    }
}

static void vera_text_set_scroll(vera_text_driver_t* driver) {
    unsigned int pixel_row = (unsigned int)driver->scroll_row << 3;

    driver->write_register(driver->context, VERA_REG_L0_VSCROLL_L, (unsigned char)pixel_row);
    driver->write_register(driver->context, VERA_REG_L0_VSCROLL_H, (unsigned char)(pixel_row >> 8));
}

static void vera_text_scroll_up(vera_text_driver_t* driver) {
    unsigned char blank_row;

    if (driver->rows < 2) {
        vera_text_blank_physical_row(driver, driver->scroll_row);
        return;
    }

    driver->scroll_row = (unsigned char)(driver->scroll_row + 1);
    if (driver->scroll_row >= VERA_MAP_ROWS) {
        driver->scroll_row = 0;
    }

    blank_row = (unsigned char)(driver->scroll_row + driver->rows - 1);
    if (blank_row >= VERA_MAP_ROWS) {
        blank_row = (unsigned char)(blank_row - VERA_MAP_ROWS);
    }

    vera_text_blank_physical_row(driver, blank_row);
    vera_text_set_scroll(driver);
}

#if VERA_TEXT_WITH_ASSETS
static void vera_text_upload_palette(vera_text_driver_t* driver) {
    unsigned int i;

    vera_text_set_address(driver, VERA_VRAM_PALETTE_ADDR);
    for (i = 0; i < 512; i++) {
        driver->write_register(driver->context, VERA_REG_DATA0, vera_palette_data[i]);
    }
}

static void vera_text_upload_font(vera_text_driver_t* driver) {
    unsigned int i;

    vera_text_set_address(driver, VERA_VRAM_FONT_ADDR);
    for (i = 0; i < 2048; i++) {
        driver->write_register(driver->context, VERA_REG_DATA0, agfa_font_code437_8x8[i]);
    }
}
#endif


void vera_text_set_cursor(vera_text_driver_t* driver, unsigned char x, unsigned char y) {
    if (driver->columns == 0 || driver->rows == 0) {
        return;
    }

    if (x >= driver->columns) {
        x = (unsigned char)(driver->columns - 1);
    }

    if (y >= driver->rows) {
        y = (unsigned char)(driver->rows - 1);
    }

    driver->cursor_x = x;
    driver->cursor_y = y;
    vera_text_set_address(driver, vera_text_position_to_address(driver, x, y));
}

static void vera_text_emit_char(vera_text_driver_t* driver,
                                unsigned char c) {
    unsigned char x;
    unsigned char y;

    x = driver->cursor_x;
    y = driver->cursor_y;

    if (c == '\r') {
        vera_text_set_cursor(driver, 0, y);
        return;
    }

    if (c == '\n') {
        x = 0;
        y = (unsigned char)(y + 1);
        if (y >= driver->rows) {
            vera_text_scroll_up(driver);
            y = (unsigned char)(driver->rows - 1);
        }
        vera_text_set_cursor(driver, x, y);
        return;
    }

    if (c == 0x1D) {
        if (x > 0) {
            x = (unsigned char)(x - 1);
        } else if (y > 0) {
            y = (unsigned char)(y - 1);
            x = (unsigned char)(driver->columns - 1);
        }
        vera_text_set_cursor(driver, x, y);
        return;
    }

    if (c == '\b' || c == 0x7F) {
        if (x > 0) {
            x = (unsigned char)(x - 1);
        } else if (y > 0) {
            y = (unsigned char)(y - 1);
            x = (unsigned char)(driver->columns - 1);
        }
        vera_text_write_cell(driver, x, y, ' ', driver->default_color);
        vera_text_set_cursor(driver, x, y);
        return;
    }

    if (c == '\t') {
        do {
            vera_text_emit_char(driver, ' ');
        } while ((driver->cursor_x & 0x03) != 0);
        return;
    }

    vera_text_write_cell(driver, x, y, c, driver->default_color);

    x = (unsigned char)(x + 1);

    if (x >= driver->columns) {
        x = 0;
        y = (unsigned char)(y + 1);
        if (y >= driver->rows) {
            vera_text_scroll_up(driver);
            y = (unsigned char)(driver->rows - 1);
        }
    }

    vera_text_set_cursor(driver, x, y);
}

void vera_text_clear(vera_text_driver_t* driver) {
    unsigned int row;

    if (driver->columns == 0 || driver->rows == 0) {
        return;
    }

    driver->scroll_row = 0;
    vera_text_set_scroll(driver);

    for (row = 0; row < VERA_MAP_ROWS; row++) {
        vera_text_blank_physical_row(driver, (unsigned char)row);
    }

    vera_text_set_cursor(driver, 0, 0);
}

void vera_text_set_color(vera_text_driver_t* driver, unsigned char color) {
    driver->default_color = (unsigned char)((color & 0xF0) | 0x0F);
}

void vera_text_init(vera_text_driver_t* driver) {
#if VERA_TEXT_WITH_ASSETS
    vera_soft_reset(driver);
#endif

    driver->write_register(driver->context, VERA_REG_CTRL, VERA_DCSEL_0);
    driver->write_register(driver->context, VERA_REG_DC_HSCALE, 0x80);
    driver->write_register(driver->context, VERA_REG_DC_VSCALE, 0x40);
    driver->write_register(driver->context, VERA_REG_DC_BORDER, 0x00);

    driver->write_register(driver->context, VERA_REG_CTRL, VERA_DCSEL_0);
    driver->write_register(driver->context, VERA_REG_DC_VIDEO, 0x11);

#if VERA_TEXT_WITH_ASSETS
    vera_text_upload_palette(driver);
    vera_text_upload_font(driver);
#endif

    driver->write_register(driver->context, VERA_REG_L0_CONFIG, driver->l0_config);
    driver->write_register(driver->context, VERA_REG_L0_MAPBASE, (unsigned char)(driver->map_base >> 9));
    driver->write_register(driver->context, VERA_REG_L0_TILEBASE, driver->l0_tilebase);
    driver->scroll_row = 0;
    vera_text_set_scroll(driver);
    driver->write_register(driver->context, VERA_REG_DC_HSCALE, 0x80);
    driver->write_register(driver->context, VERA_REG_DC_VSCALE, 0x40);

    vera_text_set_cursor(driver, 0, 0);
    vera_text_clear(driver);
}

void vera_text_putc(vera_text_driver_t* driver, char c) {
    if (driver->columns == 0 || driver->rows == 0) {
        return;
    }

    vera_text_emit_char(driver, (unsigned char)c);
}

void vera_text_puts(vera_text_driver_t* driver, const char* s) {
    if (driver->columns == 0 || driver->rows == 0) {
        return;
    }

    while (*s != '\0') {
        vera_text_putc(driver, *s++);
    }
}
