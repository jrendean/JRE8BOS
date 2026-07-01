#include "driver_vera_text.h"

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

extern const unsigned char agfa_font_code437_8x8[2048];
extern const unsigned int agfa_font_code437_8x8_size;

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
    0x12,0x01,0x34,0x03,0x46,0x05,0x68,0x07,0x8A,0x09,0x9C,0x0B,0xBE,0x0F,0x11,0x02,
    0x23,0x04,0x35,0x06,0x47,0x08,0x59,0x0A,0x6B,0x0C,0x7D,0x0F,0x01,0x02,0x13,0x04,
    0x15,0x06,0x26,0x08,0x28,0x0A,0x3A,0x0C,0x3C,0x0F,0x01,0x02,0x03,0x04,0x04,0x06,
    0x06,0x08,0x08,0x0A,0x09,0x0C,0x0B,0x0F
};

//static unsigned char vera_default_font_data[2048];
//static unsigned char vera_default_font_ready;

static void vera_delay_short(void) {
    volatile unsigned int delay;

    for (delay = 0; delay < 0x6000; delay++) {
    }
}

static unsigned char vera_text_compute_scale(unsigned int current, unsigned int reference) {
    unsigned int scale;

    if (current == 0 || reference == 0) {
        return VERA_DC_SCALE_BASE;
    }

    scale = ((unsigned int)VERA_DC_SCALE_BASE * reference + (current / 2U)) / current;
    if (scale > 0xFFU) {
        scale = 0xFFU;
    }

    return (unsigned char)scale;
}

static void vera_soft_reset(vera_text_driver_t* driver) {
    driver->write_register(driver->context, VERA_REG_CTRL, 0x80);
    //vera_delay_short();
    driver->write_register(driver->context, VERA_REG_CTRL, 0x00);
    //vera_delay_short();
}

// static unsigned char vera_ascii_5x7_row(unsigned char c, unsigned char row) {
//     if (c >= 'a' && c <= 'z') {
//         c = (unsigned char)(c - ('a' - 'A'));
//     }

//     switch (c) {
//         case 'A': { static const unsigned char p[7] = { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }; return p[row]; }
//         case 'B': { static const unsigned char p[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E }; return p[row]; }
//         case 'C': { static const unsigned char p[7] = { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E }; return p[row]; }
//         case 'D': { static const unsigned char p[7] = { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C }; return p[row]; }
//         case 'E': { static const unsigned char p[7] = { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F }; return p[row]; }
//         case 'F': { static const unsigned char p[7] = { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 }; return p[row]; }
//         case 'G': { static const unsigned char p[7] = { 0x0F, 0x10, 0x10, 0x13, 0x11, 0x11, 0x0F }; return p[row]; }
//         case 'H': { static const unsigned char p[7] = { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }; return p[row]; }
//         case 'I': { static const unsigned char p[7] = { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E }; return p[row]; }
//         case 'J': { static const unsigned char p[7] = { 0x01, 0x01, 0x01, 0x01, 0x11, 0x11, 0x0E }; return p[row]; }
//         case 'K': { static const unsigned char p[7] = { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 }; return p[row]; }
//         case 'L': { static const unsigned char p[7] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F }; return p[row]; }
//         case 'M': { static const unsigned char p[7] = { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 }; return p[row]; }
//         case 'N': { static const unsigned char p[7] = { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 }; return p[row]; }
//         case 'O': { static const unsigned char p[7] = { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }; return p[row]; }
//         case 'P': { static const unsigned char p[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 }; return p[row]; }
//         case 'Q': { static const unsigned char p[7] = { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D }; return p[row]; }
//         case 'R': { static const unsigned char p[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 }; return p[row]; }
//         case 'S': { static const unsigned char p[7] = { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E }; return p[row]; }
//         case 'T': { static const unsigned char p[7] = { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 }; return p[row]; }
//         case 'U': { static const unsigned char p[7] = { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }; return p[row]; }
//         case 'V': { static const unsigned char p[7] = { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 }; return p[row]; }
//         case 'W': { static const unsigned char p[7] = { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 }; return p[row]; }
//         case 'X': { static const unsigned char p[7] = { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 }; return p[row]; }
//         case 'Y': { static const unsigned char p[7] = { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 }; return p[row]; }
//         case 'Z': { static const unsigned char p[7] = { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F }; return p[row]; }

//         case '0': { static const unsigned char p[7] = { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }; return p[row]; }
//         case '1': { static const unsigned char p[7] = { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }; return p[row]; }
//         case '2': { static const unsigned char p[7] = { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F }; return p[row]; }
//         case '3': { static const unsigned char p[7] = { 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E }; return p[row]; }
//         case '4': { static const unsigned char p[7] = { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }; return p[row]; }
//         case '5': { static const unsigned char p[7] = { 0x1F, 0x10, 0x10, 0x1E, 0x01, 0x01, 0x1E }; return p[row]; }
//         case '6': { static const unsigned char p[7] = { 0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E }; return p[row]; }
//         case '7': { static const unsigned char p[7] = { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }; return p[row]; }
//         case '8': { static const unsigned char p[7] = { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }; return p[row]; }
//         case '9': { static const unsigned char p[7] = { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E }; return p[row]; }

//         case ' ': return 0x00;
//         case '.': return (row == 6) ? 0x04 : 0x00;
//         case ',': return (row == 5) ? 0x04 : ((row == 6) ? 0x08 : 0x00);
//         case ':': return (row == 2 || row == 5) ? 0x04 : 0x00;
//         case ';': return (row == 2) ? 0x04 : ((row == 5) ? 0x04 : ((row == 6) ? 0x08 : 0x00));
//         case '-': return (row == 3) ? 0x0E : 0x00;
//         case '_': return (row == 6) ? 0x1F : 0x00;
//         case '=': return (row == 2 || row == 4) ? 0x0E : 0x00;
//         case '+': return (row == 3) ? 0x0E : ((row == 2 || row == 4) ? 0x04 : 0x00);
//         case '/': return (unsigned char)((row <= 6) ? (0x01 << row) : 0x00);
//         case '\\': return (unsigned char)((row <= 6) ? (0x10 >> row) : 0x00);
//         case '(': return (unsigned char)((row >= 1 && row <= 5) ? ((row == 1 || row == 5) ? 0x04 : 0x08) : 0x00);
//         case ')': return (unsigned char)((row >= 1 && row <= 5) ? ((row == 1 || row == 5) ? 0x04 : 0x02) : 0x00);
//         case '[': return (unsigned char)((row >= 1 && row <= 5) ? ((row == 1 || row == 5) ? 0x0E : 0x08) : 0x00);
//         case ']': return (unsigned char)((row >= 1 && row <= 5) ? ((row == 1 || row == 5) ? 0x0E : 0x02) : 0x00);
//         case '<': return (unsigned char)((row == 2) ? 0x02 : ((row == 3) ? 0x04 : ((row == 4) ? 0x02 : 0x00)));
//         case '>': return (unsigned char)((row == 2) ? 0x08 : ((row == 3) ? 0x04 : ((row == 4) ? 0x08 : 0x00)));
//         case '!': return (row <= 4) ? 0x04 : ((row == 6) ? 0x04 : 0x00);
//         case '?': return (unsigned char)((row == 0) ? 0x0E : ((row == 1) ? 0x11 : ((row == 2) ? 0x01 : ((row == 3) ? 0x02 : ((row == 4) ? 0x04 : ((row == 6) ? 0x04 : 0x00))))));
//         case '*': return (unsigned char)((row == 1 || row == 5) ? 0x11 : ((row == 3) ? 0x0A : 0x04));
//         case '"': return (row == 0 || row == 1) ? 0x0A : 0x00;
//         case '\'': return (row == 0 || row == 1) ? 0x04 : 0x00;

//         default:
//             if (c < 0x20) {
//                 return 0x00;
//             }
//             return (unsigned char)((row == 0) ? 0x0E : ((row == 1 || row == 2) ? 0x11 : ((row == 3) ? 0x02 : ((row == 4) ? 0x04 : ((row == 6) ? 0x04 : 0x00)))));
//     }
// }

// static void vera_build_default_font(void) {
//     unsigned int c;
//     unsigned int row;

//     for (c = 0; c < 256; c++) {
//         for (row = 0; row < 8; row++) {
//             unsigned char bits = 0;
//             if (row < 7) {
//                 bits = (unsigned char)(vera_ascii_5x7_row((unsigned char)c, (unsigned char)row) << 1);
//             }
//             vera_default_font_data[(c * 8) + row] = bits;
//         }
//     }

//     vera_default_font_ready = 1;
// }

static void vera_text_set_address(vera_text_driver_t* driver, unsigned long address) {
    driver->write_register(driver->context, VERA_REG_CTRL, 0x00);
    driver->write_register(driver->context, VERA_REG_ADDR_L, (unsigned char)(address & 0x00ff));
    driver->write_register(driver->context, VERA_REG_ADDR_M, (unsigned char)((address >> 8) & 0x00ff));
    driver->write_register(driver->context, VERA_REG_ADDR_H, (unsigned char)(VERA_ADDR_INC_1 | ((address >> 16) & 0x01)));
}

static unsigned long vera_text_get_address(const vera_text_driver_t* driver) {
    unsigned long address;
    unsigned char low;
    unsigned char mid;
    unsigned char high;

    driver->write_register(driver->context, VERA_REG_CTRL, 0x00);
    low = driver->read_register(driver->context, VERA_REG_ADDR_L);
    mid = driver->read_register(driver->context, VERA_REG_ADDR_M);
    high = driver->read_register(driver->context, VERA_REG_ADDR_H);

    address = (unsigned long)low;
    address |= ((unsigned long)mid << 8);
    address |= ((unsigned long)(high & 0x01) << 16);

    return address;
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

static void vera_text_upload_palette(vera_text_driver_t* driver) {
    unsigned int i;

    vera_text_set_address(driver, VERA_VRAM_PALETTE_ADDR);
    for (i = 0; i < 512; i++) {
        driver->write_register(driver->context, VERA_REG_DATA0, vera_palette_data[i]);
    }
}

static void vera_text_upload_font(vera_text_driver_t* driver) {
    unsigned int i;

    // if (agfa_font_code437_8x8_size < 2048U) {
    //     // if (!vera_default_font_ready) {
    //     //     vera_build_default_font();
    //     // }
    // }

    vera_text_set_address(driver, VERA_VRAM_FONT_ADDR);
    for (i = 0; i < 2048; i++) {
        //if (agfa_font_code437_8x8_size >= 2048U) {
            driver->write_register(driver->context, VERA_REG_DATA0, agfa_font_code437_8x8[i]);
        //} else {
        //     driver->write_register(driver->context, VERA_REG_DATA0, vera_default_font_data[i]);
        // }
    }
}

// static void vera_text_color_sweep(vera_text_driver_t* driver) {
//     unsigned char color;
//     unsigned char saved_color = driver->default_color;

//     for (color = 0; color < 16; color++) {
//         driver->write_register(driver->context, VERA_REG_CTRL, VERA_DCSEL_0);
//         driver->write_register(driver->context, VERA_REG_DC_BORDER, color);
//         driver->default_color = (unsigned char)((color << 4) | 0x0F);
//         vera_text_clear(driver);
//         vera_delay_short();
//     }

//     driver->write_register(driver->context, VERA_REG_CTRL, VERA_DCSEL_0);
//     driver->write_register(driver->context, VERA_REG_DC_BORDER, 0x00);
//     driver->default_color = saved_color;
// }

void vera_text_set_cursor(vera_text_driver_t* driver, unsigned char x, unsigned char y) {
    if (driver->columns == 0 || driver->rows == 0) {
        return;
    }

    if (x >= driver->columns) {
        x = 0;
    }

    if (y >= driver->rows) {
        y = 0;
    }

    vera_text_set_address(driver, vera_text_position_to_address(driver, x, y));
}

static void vera_text_emit_char(vera_text_driver_t* driver,
                                unsigned char c) {
    unsigned long address;
    unsigned long offset;
    unsigned char x;
    unsigned char y;

    address = vera_text_get_address(driver);
    if (address < driver->map_base) {
        address = driver->map_base;
    }

    offset = (unsigned long)(address - driver->map_base);
    y = (unsigned char)((offset >> 8) & 0xff);
    x = (unsigned char)(((unsigned char)offset) >> 1);

    if (driver->rows != 0 && y >= driver->rows) {
        y = 0;
    }
    if (driver->columns != 0 && x >= driver->columns) {
        x = 0;
    }

    if (c == '\r') {
        return;
    }

    if (c == '\n') {
        x = 0;
        y = (unsigned char)(y + 1);
        if (y >= driver->rows) {
            y = 0;
        }
        vera_text_set_address(driver, vera_text_position_to_address(driver, x, y));
        return;
    }

    vera_text_write_cell(driver, x, y, c, driver->default_color);

    x = (unsigned char)(x + 1);

    if (x >= driver->columns) {
        x = 0;
        y = (unsigned char)(y + 1);
        if (y >= driver->rows) {
            y = 0;
        }
        vera_text_set_address(driver, vera_text_position_to_address(driver, x, y));
    }
}

void vera_text_clear(vera_text_driver_t* driver) {
    unsigned int total_cells;
    unsigned int row;
    unsigned int i;

    if (driver->columns == 0 || driver->rows == 0) {
        return;
    }

    total_cells = (unsigned int)driver->columns * (unsigned int)driver->rows;
    for (row = 0; row < (unsigned int)driver->rows; row++) {
        vera_text_set_address(driver, vera_text_position_to_address(driver, 0, (unsigned char)row));
        for (i = 0; i < (unsigned int)driver->columns; i++) {
            driver->write_register(driver->context, VERA_REG_DATA0, ' ');
            driver->write_register(driver->context, VERA_REG_DATA0, driver->default_color);
        }
    }

    vera_text_set_cursor(driver, 0, 0);
}

void vera_text_set_color(vera_text_driver_t* driver, unsigned char color) {
    driver->default_color = (unsigned char)((color & 0xF0) | 0x0F);
}

void vera_text_init(vera_text_driver_t* driver) {
    // unsigned int i;

    vera_soft_reset(driver);

    driver->write_register(driver->context, VERA_REG_CTRL, VERA_DCSEL_0);
    driver->write_register(driver->context, VERA_REG_DC_HSCALE, 0x80);
    driver->write_register(driver->context, VERA_REG_DC_VSCALE, 0x40);
    driver->write_register(driver->context, VERA_REG_DC_BORDER, 0x00);

    driver->write_register(driver->context, VERA_REG_CTRL, VERA_DCSEL_0);
    driver->write_register(driver->context, VERA_REG_DC_VIDEO, 0x11);

    vera_text_upload_palette(driver);
    vera_text_upload_font(driver);

    driver->write_register(driver->context, VERA_REG_L0_CONFIG, driver->l0_config);
    driver->write_register(driver->context, VERA_REG_L0_MAPBASE, (unsigned char)(driver->map_base >> 9));
    driver->write_register(driver->context, VERA_REG_L0_TILEBASE, driver->l0_tilebase);
    driver->write_register(driver->context, VERA_REG_DC_HSCALE, 0x80);
    driver->write_register(driver->context, VERA_REG_DC_VSCALE, 0x40);

    // for (i = 0; i < 7; i++) {
    //     vera_delay_short();
    // }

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