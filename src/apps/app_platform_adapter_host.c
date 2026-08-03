#include "app_platform_adapter_host.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define ADAPTER_PORTB 0xFE20
#define ADAPTER_DDRB  0xFE22

#define ADAPTER_LATCH 0x02
#define ADAPTER_CLOCK 0x04
#define ADAPTER_DATA  0x08
#define ADAPTER_READY 0x10
#define ADAPTER_DELAY_LOOPS 16

static unsigned char adapter_port_shadow;

static void adapter_commit(void) {
    MMIO8(ADAPTER_PORTB) = adapter_port_shadow;
}

static void adapter_set_line(unsigned char mask, unsigned char high) {
    if (high) {
        adapter_port_shadow |= mask;
    } else {
        adapter_port_shadow &= (unsigned char)~mask;
    }
    adapter_commit();
}

static void adapter_set_latch_hw(void* context, unsigned char high) {
    (void)context;
    adapter_set_line(ADAPTER_LATCH, high);
}

static void adapter_set_clock_hw(void* context, unsigned char high) {
    (void)context;
    adapter_set_line(ADAPTER_CLOCK, high);
}

static unsigned char adapter_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((MMIO8(ADAPTER_PORTB) & ADAPTER_DATA) != 0);
}

static unsigned char adapter_read_ready_hw(void* context) {
    (void)context;
    return (unsigned char)((MMIO8(ADAPTER_PORTB) & ADAPTER_READY) != 0);
}

static void adapter_delay_hw(void* context) {
    volatile unsigned char delay;
    (void)context;

    for (delay = 0; delay < ADAPTER_DELAY_LOOPS; delay++) {
    }
}

void app_platform_adapter_host_init(void) {
    adapter_port_shadow = MMIO8(ADAPTER_PORTB);
    adapter_port_shadow &= (unsigned char)~(ADAPTER_LATCH | ADAPTER_CLOCK);
    adapter_commit();
    MMIO8(ADAPTER_DDRB) = (unsigned char)((MMIO8(ADAPTER_DDRB) |
                                           ADAPTER_LATCH |
                                           ADAPTER_CLOCK) &
                                          (unsigned char)~(ADAPTER_DATA |
                                                           ADAPTER_READY));
}

#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define ADAPTER_PORT_B 0x41
#define ADAPTER_PORT_C 0x42
#define ADAPTER_CONTROL_PORT 0x43
#define ADAPTER_8255_CTRL 0x81

#define ADAPTER_LATCH 0x10
#define ADAPTER_CLOCK 0x20
#define ADAPTER_DATA  0x01
#define ADAPTER_READY 0x02
#define ADAPTER_DELAY_READS 32

static unsigned char adapter_port_shadow;

static void z80_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

static void adapter_commit(void) {
    z80_port_write(ADAPTER_PORT_B, adapter_port_shadow);
}

static void adapter_set_line(unsigned char mask, unsigned char high) {
    if (high) {
        adapter_port_shadow |= mask;
    } else {
        adapter_port_shadow &= (unsigned char)~mask;
    }
    adapter_commit();
}

static void adapter_set_latch_hw(void* context, unsigned char high) {
    (void)context;
    adapter_set_line(ADAPTER_LATCH, high);
}

static void adapter_set_clock_hw(void* context, unsigned char high) {
    (void)context;
    adapter_set_line(ADAPTER_CLOCK, high);
}

static unsigned char adapter_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(ADAPTER_PORT_C) & ADAPTER_DATA) != 0);
}

static unsigned char adapter_read_ready_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(ADAPTER_PORT_C) & ADAPTER_READY) != 0);
}

static void adapter_delay_hw(void* context) {
    unsigned char delay;
    (void)context;

    for (delay = 0; delay < ADAPTER_DELAY_READS; delay++) {
        (void)z80_io_read_asm(ADAPTER_PORT_C);
    }
}

void app_platform_adapter_host_init(void) {
    z80_port_write(ADAPTER_CONTROL_PORT, ADAPTER_8255_CTRL);
    adapter_port_shadow = z80_io_read_asm(ADAPTER_PORT_B);
    adapter_port_shadow &= (unsigned char)~(ADAPTER_LATCH | ADAPTER_CLOCK);
    adapter_commit();
}
#endif

static input_adapter_driver_t adapter_driver = {
    0,
    adapter_set_latch_hw,
    adapter_set_clock_hw,
    adapter_read_data_hw,
    adapter_read_ready_hw,
    adapter_delay_hw
};

unsigned char app_platform_adapter_host_ready(void) {
    return input_adapter_ready(&adapter_driver);
}

unsigned char app_platform_adapter_host_read_data_line(void) {
    return adapter_read_data_hw(0);
}

void app_platform_adapter_host_read_message(input_adapter_message_t* message) {
    input_adapter_read_message(&adapter_driver, message);
}
