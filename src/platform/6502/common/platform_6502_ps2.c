#include "driver_ps2_keyboard.h"
#include "platform.h"

#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define VIA2_PORTA 0xFE21
#define VIA2_DDRA  0xFE23

#define PS2_CLK  0x40
#define PS2_DATA 0x80

static unsigned char via2_porta_shadow;

static void via2_porta_commit(void) {
    MMIO8(VIA2_PORTA) = via2_porta_shadow;
}

static void ps2_set_line_low_hw(unsigned char mask, unsigned char low) {
    if (low != 0) {
        via2_porta_shadow &= (unsigned char)~mask;
        via2_porta_commit();
        MMIO8(VIA2_DDRA) |= mask;
    } else {
        MMIO8(VIA2_DDRA) &= (unsigned char)~mask;
    }
}

static void ps2_set_clock_low_hw(void* context, unsigned char low) {
    (void)context;
    ps2_set_line_low_hw(PS2_CLK, low);
}

static void ps2_set_data_low_hw(void* context, unsigned char low) {
    (void)context;
    ps2_set_line_low_hw(PS2_DATA, low);
}

static unsigned char ps2_read_clock_hw(void* context) {
    (void)context;
    return (unsigned char)((MMIO8(VIA2_PORTA) & PS2_CLK) != 0);
}

static unsigned char ps2_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((MMIO8(VIA2_PORTA) & PS2_DATA) != 0);
}

static void ps2_delay_hw(void* context) {
    volatile unsigned char delay;
    (void)context;

    for (delay = 0; delay < 8; delay++) {
    }
}

static ps2_keyboard_driver_t ps2_keyboard = {
    0,
    ps2_set_clock_low_hw,
    ps2_set_data_low_hw,
    ps2_read_clock_hw,
    ps2_read_data_hw,
    ps2_delay_hw
};

static void platform_ps2_configure(void) {
    via2_porta_shadow = MMIO8(VIA2_PORTA);
}

void platform_ps2_keyboard_init(void) {
    platform_ps2_configure();
    ps2_keyboard_init(&ps2_keyboard);
}

unsigned char platform_ps2_keyboard_reset(void) {
    platform_ps2_keyboard_init();
    return ps2_keyboard_send_command(&ps2_keyboard, 0xFF);
}

unsigned char platform_ps2_keyboard_read_scancode(unsigned char* scancode) {
    return ps2_keyboard_read_scancode(&ps2_keyboard, scancode);
}

unsigned char platform_ps2_keyboard_read_char(char* c) {
    return ps2_keyboard_read_char(&ps2_keyboard, c);
}

char platform_ps2_keyboard_getc(void) {
    return ps2_keyboard_getc(&ps2_keyboard);
}
