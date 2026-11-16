#include <assert.h>
#include <stdio.h>

void app_bench_marker_init(void);
void app_bench_marker_start(void);
void app_bench_marker_stop(void);

#if defined(_6502)
#define marker_register (*((volatile unsigned char*)0xFE24))
#else
static unsigned char marker_register;
unsigned char z80_io_read_asm(unsigned char port) {
    assert(port == 0x24);
    return marker_register;
}
void z80_io_write_asm(unsigned int port_and_value) {
    assert((port_and_value >> 8) == 0x24);
    marker_register = (unsigned char)port_and_value;
}
#endif

int main(void) {
    marker_register = 0x2A; /* LED1 off; other modem bits must be preserved. */
    app_bench_marker_init();
    app_bench_marker_start();
    assert(marker_register == 0x2E);
    marker_register |= 0x10; /* Preserve unrelated changes made while active. */
    app_bench_marker_stop();
    assert(marker_register == 0x3A);
    marker_register = 0x2E; /* Initially on: stop must leave it on. */
    app_bench_marker_init();
    app_bench_marker_start();
    app_bench_marker_stop();
    assert(marker_register == 0x2E);
    puts("benchmark marker tests passed");
    return 0;
}
