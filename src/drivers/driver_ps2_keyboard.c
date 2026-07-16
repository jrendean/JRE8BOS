#include "driver_ps2_keyboard.h"

#define PS2_ACK 0xFA
#define PS2_EXTENDED 0xE0
#define PS2_RELEASE 0xF0

#define PS2_SHIFT 0x01
#define PS2_CTRL  0x02
#define PS2_ALT   0x04
#define PS2_CAPS  0x08
#define PS2_E0    0x10
#define PS2_BREAK 0x20

static unsigned char ps2_state;

static void ps2_delay(ps2_keyboard_driver_t* driver) {
    if (driver != 0 && driver->delay != 0) {
        driver->delay(driver->context);
    }
}

static void ps2_set_clock_low(ps2_keyboard_driver_t* driver, unsigned char low) {
    if (driver != 0 && driver->set_clock_low != 0) {
        driver->set_clock_low(driver->context, low ? 1 : 0);
    }
}

static void ps2_set_data_low(ps2_keyboard_driver_t* driver, unsigned char low) {
    if (driver != 0 && driver->set_data_low != 0) {
        driver->set_data_low(driver->context, low ? 1 : 0);
    }
}

static unsigned char ps2_read_clock(ps2_keyboard_driver_t* driver) {
    if (driver == 0 || driver->read_clock == 0) {
        return 1;
    }

    return driver->read_clock(driver->context) ? 1 : 0;
}

static unsigned char ps2_read_data(ps2_keyboard_driver_t* driver) {
    if (driver == 0 || driver->read_data == 0) {
        return 1;
    }

    return driver->read_data(driver->context) ? 1 : 0;
}

static unsigned char ps2_wait_clock(ps2_keyboard_driver_t* driver, unsigned char level) {
    unsigned int timeout;

    for (timeout = 0; timeout < 30000; timeout++) {
        if (ps2_read_clock(driver) == level) {
            return 1;
        }
        ps2_delay(driver);
    }

    return 0;
}

static unsigned char ps2_wait_falling_clock(ps2_keyboard_driver_t* driver) {
    if (!ps2_wait_clock(driver, 1)) {
        return 0;
    }

    return ps2_wait_clock(driver, 0);
}

void ps2_keyboard_init(ps2_keyboard_driver_t* driver) {
    ps2_state = 0;
    ps2_set_data_low(driver, 0);
    ps2_set_clock_low(driver, 0);
    ps2_delay(driver);
}

unsigned char ps2_keyboard_read_scancode(ps2_keyboard_driver_t* driver, unsigned char* scancode) {
    unsigned char bit;
    unsigned char value = 0;
    unsigned char parity = 1;

    if (scancode == 0) {
        return 0;
    }

    ps2_set_data_low(driver, 0);
    ps2_set_clock_low(driver, 0);

    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }
    if (ps2_read_data(driver) != 0) {
        return 0;
    }

    for (bit = 0; bit < 8; bit++) {
        if (!ps2_wait_falling_clock(driver)) {
            return 0;
        }
        if (ps2_read_data(driver) != 0) {
            value |= (unsigned char)(1 << bit);
            parity ^= 1;
        }
    }

    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }
    if (ps2_read_data(driver) != parity) {
        return 0;
    }

    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }
    if (ps2_read_data(driver) == 0) {
        return 0;
    }

    ps2_set_clock_low(driver, 1);
    *scancode = value;
    return 1;
}

unsigned char ps2_keyboard_send_command(ps2_keyboard_driver_t* driver, unsigned char command) {
    unsigned char bit;
    unsigned char parity = 1;
    unsigned char scancode;

    ps2_set_data_low(driver, 0);
    ps2_set_clock_low(driver, 1);
    for (bit = 0; bit < 64; bit++) {
        ps2_delay(driver);
    }

    ps2_set_data_low(driver, 1);
    ps2_set_clock_low(driver, 0);

    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }

    for (bit = 0; bit < 8; bit++) {
        ps2_set_data_low(driver, (unsigned char)((command & 0x01) == 0));
        if ((command & 0x01) != 0) {
            parity ^= 1;
        }
        command = (unsigned char)(command >> 1);
        if (!ps2_wait_falling_clock(driver)) {
            return 0;
        }
    }

    ps2_set_data_low(driver, (unsigned char)(parity == 0));
    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }

    ps2_set_data_low(driver, 0);
    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }
    if (!ps2_wait_falling_clock(driver)) {
        return 0;
    }

    ps2_set_clock_low(driver, 1);
    if (!ps2_keyboard_read_scancode(driver, &scancode)) {
        return 0;
    }

    return (unsigned char)(scancode == PS2_ACK);
}

static char ps2_letter(unsigned char scancode) {
    switch (scancode) {
        case 0x1C: return 'a';
        case 0x32: return 'b';
        case 0x21: return 'c';
        case 0x23: return 'd';
        case 0x24: return 'e';
        case 0x2B: return 'f';
        case 0x34: return 'g';
        case 0x33: return 'h';
        case 0x43: return 'i';
        case 0x3B: return 'j';
        case 0x42: return 'k';
        case 0x4B: return 'l';
        case 0x3A: return 'm';
        case 0x31: return 'n';
        case 0x44: return 'o';
        case 0x4D: return 'p';
        case 0x15: return 'q';
        case 0x2D: return 'r';
        case 0x1B: return 's';
        case 0x2C: return 't';
        case 0x3C: return 'u';
        case 0x2A: return 'v';
        case 0x1D: return 'w';
        case 0x22: return 'x';
        case 0x35: return 'y';
        case 0x1A: return 'z';
        default: return 0;
    }
}

static char ps2_symbol(unsigned char scancode, unsigned char shifted) {
    switch (scancode) {
        case 0x16: return shifted ? '!' : '1';
        case 0x1E: return shifted ? '@' : '2';
        case 0x26: return shifted ? '#' : '3';
        case 0x25: return shifted ? '$' : '4';
        case 0x2E: return shifted ? '%' : '5';
        case 0x36: return shifted ? '^' : '6';
        case 0x3D: return shifted ? '&' : '7';
        case 0x3E: return shifted ? '*' : '8';
        case 0x46: return shifted ? '(' : '9';
        case 0x45: return shifted ? ')' : '0';
        case 0x0E: return shifted ? '~' : '`';
        case 0x4E: return shifted ? '_' : '-';
        case 0x55: return shifted ? '+' : '=';
        case 0x54: return shifted ? '{' : '[';
        case 0x5B: return shifted ? '}' : ']';
        case 0x5D: return shifted ? '|' : '\\';
        case 0x4C: return shifted ? ':' : ';';
        case 0x52: return shifted ? '"' : '\'';
        case 0x41: return shifted ? '<' : ',';
        case 0x49: return shifted ? '>' : '.';
        case 0x4A: return shifted ? '?' : '/';
        case 0x29: return ' ';
        case 0x0D: return '\t';
        case 0x5A: return '\r';
        case 0x66: return '\b';
        case 0x76: return 0x1B;
        default: return 0;
    }
}

static char ps2_translate(unsigned char scancode) {
    unsigned char shifted = (unsigned char)((ps2_state & PS2_SHIFT) != 0);
    char c;

    if (scancode == PS2_EXTENDED) {
        ps2_state |= PS2_E0;
        return 0;
    }
    if (scancode == PS2_RELEASE) {
        ps2_state |= PS2_BREAK;
        return 0;
    }

    if ((ps2_state & PS2_BREAK) != 0) {
        if (scancode == 0x12 || scancode == 0x59) {
            ps2_state &= (unsigned char)~PS2_SHIFT;
        } else if (scancode == 0x14) {
            ps2_state &= (unsigned char)~PS2_CTRL;
        } else if (scancode == 0x11) {
            ps2_state &= (unsigned char)~PS2_ALT;
        }
        ps2_state &= (unsigned char)~(PS2_BREAK | PS2_E0);
        return 0;
    }

    if (scancode == 0x12 || scancode == 0x59) {
        ps2_state |= PS2_SHIFT;
        ps2_state &= (unsigned char)~PS2_E0;
        return 0;
    }
    if (scancode == 0x14) {
        ps2_state |= PS2_CTRL;
        ps2_state &= (unsigned char)~PS2_E0;
        return 0;
    }
    if (scancode == 0x11) {
        ps2_state |= PS2_ALT;
        ps2_state &= (unsigned char)~PS2_E0;
        return 0;
    }
    if (scancode == 0x58) {
        ps2_state ^= PS2_CAPS;
        return 0;
    }

    c = ps2_letter(scancode);
    if (c != 0) {
        if (((ps2_state & PS2_CAPS) != 0) != (shifted != 0)) {
            c = (char)(c - ('a' - 'A'));
        }
        if ((ps2_state & PS2_CTRL) != 0) {
            c = (char)(c & 0x1F);
        }
        ps2_state &= (unsigned char)~PS2_E0;
        return c;
    }

    c = ps2_symbol(scancode, shifted);
    ps2_state &= (unsigned char)~PS2_E0;
    return c;
}

unsigned char ps2_keyboard_read_char(ps2_keyboard_driver_t* driver, char* c) {
    unsigned char scancode;
    char translated;

    if (c == 0) {
        return 0;
    }

    while (ps2_keyboard_read_scancode(driver, &scancode)) {
        translated = ps2_translate(scancode);
        if (translated != 0) {
            *c = translated;
            return 1;
        }
    }

    return 0;
}

char ps2_keyboard_getc(ps2_keyboard_driver_t* driver) {
    char c;

    while (!ps2_keyboard_read_char(driver, &c)) {
    }

    return c;
}
