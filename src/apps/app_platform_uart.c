#include "app_platform_uart.h"
#include "driver_16550.h"
#ifdef _Z80
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;
#else
/* Runtime base prevents indexed-store dummy reads from consuming UART RX. */
static volatile unsigned int uart_base=0xfe20;
#endif
static unsigned char read_uart(void* context,unsigned char reg) {
    (void)context;
#ifdef _Z80
    return z80_io_read_asm((unsigned char)(0x20+reg));
#else
    return *((volatile unsigned char*)(uart_base+reg));
#endif
}
static void write_uart(void* context,unsigned char reg,unsigned char value) {
    (void)context;
#ifdef _Z80
    z80_io_write_asm(((unsigned int)(0x20+reg)<<8)|value);
#else
    *((volatile unsigned char*)(uart_base+reg))=value;
#endif
}
static uart16550_driver_t uart;
void app_uart_bind(void) {
    uart.context=0; uart.read=read_uart; uart.write=write_uart;
}
unsigned char app_uart_get(void) { return (unsigned char)uart16550_getc(&uart); }
void app_uart_put(unsigned char value) { uart16550_putc(&uart,(char)value); }
