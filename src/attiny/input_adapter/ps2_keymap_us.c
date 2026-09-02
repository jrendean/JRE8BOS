#include <avr/pgmspace.h>

#include "adapter_protocol.h"
#include "ps2_keymap_us.h"

typedef struct {
    unsigned char scan_code;
    unsigned char normal;
    unsigned char shifted;
} ps2_key_entry_t;

static const ps2_key_entry_t ps2_keymap_us[] PROGMEM = {
    { 0x0D, '\t', '\t' },
    { 0x0E, '`', '~' },
    { 0x15, 'q', 'Q' },
    { 0x16, '1', '!' },
    { 0x1A, 'z', 'Z' },
    { 0x1B, 's', 'S' },
    { 0x1C, 'a', 'A' },
    { 0x1D, 'w', 'W' },
    { 0x1E, '2', '@' },
    { 0x21, 'c', 'C' },
    { 0x22, 'x', 'X' },
    { 0x23, 'd', 'D' },
    { 0x24, 'e', 'E' },
    { 0x25, '4', '$' },
    { 0x26, '3', '#' },
    { 0x29, ' ', ' ' },
    { 0x2A, 'v', 'V' },
    { 0x2B, 'f', 'F' },
    { 0x2C, 't', 'T' },
    { 0x2D, 'r', 'R' },
    { 0x2E, '5', '%' },
    { 0x31, 'n', 'N' },
    { 0x32, 'b', 'B' },
    { 0x33, 'h', 'H' },
    { 0x34, 'g', 'G' },
    { 0x35, 'y', 'Y' },
    { 0x36, '6', '^' },
    { 0x3A, 'm', 'M' },
    { 0x3B, 'j', 'J' },
    { 0x3C, 'u', 'U' },
    { 0x3D, '7', '&' },
    { 0x3E, '8', '*' },
    { 0x41, ',', '<' },
    { 0x42, 'k', 'K' },
    { 0x43, 'i', 'I' },
    { 0x44, 'o', 'O' },
    { 0x45, '0', ')' },
    { 0x46, '9', '(' },
    { 0x49, '.', '>' },
    { 0x4A, '/', '?' },
    { 0x4B, 'l', 'L' },
    { 0x4C, ';', ':' },
    { 0x4D, 'p', 'P' },
    { 0x4E, '-', '_' },
    { 0x52, '\'', '"' },
    { 0x54, '[', '{' },
    { 0x55, '=', '+' },
    { 0x5A, '\r', '\r' },
    { 0x5B, ']', '}' },
    { 0x5D, '\\', '|' },
    { 0x66, '\b', '\b' },
    { 0x69, '1', '1' },
    { 0x6B, '4', '4' },
    { 0x6C, '7', '7' },
    { 0x70, '0', '0' },
    { 0x71, '.', '.' },
    { 0x72, '2', '2' },
    { 0x73, '5', '5' },
    { 0x74, '6', '6' },
    { 0x75, '8', '8' },
    { 0x76, 0x1B, 0x1B },
    { 0x79, '+', '+' },
    { 0x7A, '3', '3' },
    { 0x7B, '-', '-' },
    { 0x7C, '*', '*' },
    { 0x7D, '9', '9' }
};

static unsigned char is_alpha(unsigned char value) {
    return (unsigned char)(value >= 'a' && value <= 'z');
}

static unsigned char ctrl_char(unsigned char value) {
    if (value >= 'a' && value <= 'z') {
        return (unsigned char)(value - 'a' + 1);
    }
    if (value >= 'A' && value <= 'Z') {
        return (unsigned char)(value - 'A' + 1);
    }
    if (value == '[') {
        return 0x1B;
    }
    if (value == '\\') {
        return 0x1C;
    }
    if (value == ']') {
        return 0x1D;
    }
    if (value == '^') {
        return 0x1E;
    }
    if (value == '_' || value == '-') {
        return 0x1F;
    }
    return 0;
}

static unsigned char lookup_regular(unsigned char scan_code,
                                    unsigned char shift,
                                    unsigned char ctrl,
                                    unsigned char caps_lock) {
    unsigned char i;
    unsigned char value;

    for (i = 0; i < sizeof(ps2_keymap_us) / sizeof(ps2_keymap_us[0]); i++) {
        if (pgm_read_byte(&ps2_keymap_us[i].scan_code) == scan_code) {
            value = pgm_read_byte(&ps2_keymap_us[i].normal);
            if (is_alpha(value)) {
                value = (shift ^ caps_lock) ?
                    pgm_read_byte(&ps2_keymap_us[i].shifted) : value;
            } else {
                value = shift ? pgm_read_byte(&ps2_keymap_us[i].shifted) :
                                value;
            }
            return ctrl ? ctrl_char(value) : value;
        }
    }

    return 0;
}

static unsigned char lookup_extended(unsigned char scan_code) {
    if (scan_code == 0x4A) {
        return '/';
    }
    if (scan_code == 0x5A) {
        return '\r';
    }
    return 0;
}

unsigned char ps2_keymap_us_translate_set2(unsigned char scan_code,
                                           unsigned char extended,
                                           unsigned char shift,
                                           unsigned char ctrl,
                                           unsigned char caps_lock) {
    unsigned char value;

    if (extended) {
        value = lookup_extended(scan_code);
        return ctrl ? ctrl_char(value) : value;
    }

    return lookup_regular(scan_code, shift, ctrl, caps_lock);
}

unsigned char ps2_keymap_us_navigation_set2(unsigned char scan_code,
                                             unsigned char extended) {
    if (!extended) {
        return 0;
    }

    switch (scan_code) {
        case 0x6B:
            return ADAPT_KEY_LEFT;
        case 0x74:
            return ADAPT_KEY_RIGHT;
        case 0x75:
            return ADAPT_KEY_UP;
        case 0x72:
            return ADAPT_KEY_DOWN;
        default:
            return 0;
    }
}
