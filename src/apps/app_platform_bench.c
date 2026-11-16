#include "driver_16550.h"

#define BENCH_MASK 0x04
static unsigned char bench_saved_state;

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define BENCH_PORT (0xFE20 + UART16550_REG_MCR)

static unsigned char bench_marker_read(void) {
    return MMIO8(BENCH_PORT);
}

static void bench_marker_write(unsigned char value) {
    MMIO8(BENCH_PORT) = value;
}

#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define BENCH_UART_MCR (0x20 + UART16550_REG_MCR)

static unsigned char bench_marker_read(void) {
    return z80_io_read_asm(BENCH_UART_MCR);
}

static void bench_marker_write(unsigned char value) {
    z80_io_write_asm(((unsigned int)BENCH_UART_MCR << 8) | value);
}

#else
static unsigned char bench_marker_read(void) { return 0; }
static void bench_marker_write(unsigned char value) { (void)value; }
#endif

void app_bench_marker_init(void) {
    bench_saved_state = (unsigned char)(bench_marker_read() & BENCH_MASK);
}

void app_bench_marker_start(void) {
    unsigned char value = bench_marker_read();
    bench_marker_write((unsigned char)(value | BENCH_MASK));
}

void app_bench_marker_stop(void) {
    unsigned char value = bench_marker_read();
    value &= (unsigned char)~BENCH_MASK;
    value |= bench_saved_state;
    bench_marker_write(value);
}
