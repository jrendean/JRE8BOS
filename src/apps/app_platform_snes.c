#include "app_platform_snes.h"
#include "driver_snes_controller.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define VIA2_PORTB 0xFE20
#define VIA2_DDRB  0xFE22

#define SNES_LATCH 0x02
#define SNES_CLOCK 0x04
#define SNES_DATA  0x08

static unsigned char snes_port_shadow;

static void snes_commit(void) {
    MMIO8(VIA2_PORTB) = snes_port_shadow;
}

static void snes_set_line(unsigned char mask, unsigned char high) {
    if (high) {
        snes_port_shadow |= mask;
    } else {
        snes_port_shadow &= (unsigned char)~mask;
    }
    snes_commit();
}

static void snes_set_latch_hw(void* context, unsigned char high) {
    (void)context;
    snes_set_line(SNES_LATCH, high);
}

static void snes_set_clock_hw(void* context, unsigned char high) {
    (void)context;
    snes_set_line(SNES_CLOCK, high);
}

static unsigned char snes_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((MMIO8(VIA2_PORTB) & SNES_DATA) != 0);
}

static void snes_delay_hw(void* context) {
    volatile unsigned char delay;
    (void)context;

    for (delay = 0; delay < 8; delay++) {
    }
}

void app_platform_snes_init(void) {
    snes_port_shadow = MMIO8(VIA2_PORTB);
    snes_port_shadow &= (unsigned char)~(SNES_LATCH | SNES_CLOCK);
    snes_commit();
    MMIO8(VIA2_DDRB) = (unsigned char)((MMIO8(VIA2_DDRB) | SNES_LATCH | SNES_CLOCK) &
                                       (unsigned char)~SNES_DATA);
}

#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define SNES_PORT_B 0x41
#define SNES_PORT_C 0x42
#define SNES_CONTROL_PORT 0x43
#define SNES_8255_CTRL 0x81

#define SNES_LATCH 0x10
#define SNES_CLOCK 0x20
#define SNES_DATA  0x01

static unsigned char snes_port_shadow;

static void z80_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

static void snes_commit(void) {
    z80_port_write(SNES_PORT_B, snes_port_shadow);
}

static void snes_set_line(unsigned char mask, unsigned char high) {
    if (high) {
        snes_port_shadow |= mask;
    } else {
        snes_port_shadow &= (unsigned char)~mask;
    }
    snes_commit();
}

static void snes_set_latch_hw(void* context, unsigned char high) {
    (void)context;
    snes_set_line(SNES_LATCH, high);
}

static void snes_set_clock_hw(void* context, unsigned char high) {
    (void)context;
    snes_set_line(SNES_CLOCK, high);
}

static unsigned char snes_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(SNES_PORT_C) & SNES_DATA) != 0);
}

static void snes_delay_hw(void* context) {
    (void)context;
    (void)z80_io_read_asm(SNES_PORT_C);
    (void)z80_io_read_asm(SNES_PORT_C);
}

void app_platform_snes_init(void) {
    z80_port_write(SNES_CONTROL_PORT, SNES_8255_CTRL);
    snes_port_shadow = z80_io_read_asm(SNES_PORT_B);
    snes_port_shadow &= (unsigned char)~(SNES_LATCH | SNES_CLOCK);
    snes_commit();
}
#endif

static snes_controller_driver_t snes_driver = {
    0,
    snes_set_latch_hw,
    snes_set_clock_hw,
    snes_read_data_hw,
    snes_delay_hw
};

unsigned int app_platform_snes_read_buttons(void) {
    snes_controller_init(&snes_driver);
    return snes_controller_read_buttons(&snes_driver);
}
