#include "platform.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define BENCH_PORT 0xFE21
#define BENCH_DDR  0xFE23
#define BENCH_MASK 0x01

static unsigned char bench_saved_state;

void app_bench_marker_init(void) {
    MMIO8(BENCH_DDR) |= BENCH_MASK;
    bench_saved_state = (unsigned char)(MMIO8(BENCH_PORT) & BENCH_MASK);
}

void app_bench_marker_start(void) {
    unsigned char value = MMIO8(BENCH_PORT);
    value |= BENCH_MASK;
    MMIO8(BENCH_PORT) = value;
}

void app_bench_marker_stop(void) {
    unsigned char value = MMIO8(BENCH_PORT);
    value &= (unsigned char)~BENCH_MASK;
    value |= bench_saved_state;
    MMIO8(BENCH_PORT) = value;
}

#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define BENCH_UART_MCR 0x24
#define BENCH_MASK 0x04

static unsigned char bench_saved_state;

static void bench_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

void app_bench_marker_init(void) {
    bench_saved_state = (unsigned char)(z80_io_read_asm(BENCH_UART_MCR) & BENCH_MASK);
}

void app_bench_marker_start(void) {
    unsigned char value = z80_io_read_asm(BENCH_UART_MCR);
    bench_port_write(BENCH_UART_MCR, (unsigned char)(value | BENCH_MASK));
}

void app_bench_marker_stop(void) {
    unsigned char value = z80_io_read_asm(BENCH_UART_MCR);
    value &= (unsigned char)~BENCH_MASK;
    value |= bench_saved_state;
    bench_port_write(BENCH_UART_MCR, value);
}

#else
void app_bench_marker_init(void) {
}

void app_bench_marker_start(void) {
}

void app_bench_marker_stop(void) {
}
#endif
