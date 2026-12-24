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
static unsigned char saved_lcr,saved_dll,saved_dlm;
static void drain(void) {
    while(!(read_uart(0,5)&64)) { }
}
static void divisor(unsigned char low,unsigned char high,unsigned char lcr) {
    drain();
    write_uart(0,3,(unsigned char)(lcr|128));
    write_uart(0,0,low); write_uart(0,1,high);
    write_uart(0,3,lcr);
}
void app_uart_bind(void) {
    uart.context=0; uart.read=read_uart; uart.write=write_uart;
    drain(); saved_lcr=read_uart(0,3);
    write_uart(0,3,(unsigned char)(saved_lcr|128));
    saved_dll=read_uart(0,0); saved_dlm=read_uart(0,1);
    write_uart(0,3,saved_lcr);
}
unsigned char app_uart_get(void) { return (unsigned char)uart16550_getc(&uart); }
#if defined(APP_UART_NONBLOCKING)
unsigned char app_uart_try_get(unsigned char* value) {
    if(!uart16550_has_rx(&uart)) return 0;
    *value=(unsigned char)uart16550_getc(&uart); return 1;
}
#endif
void app_uart_put(unsigned char value) { uart16550_putc(&uart,(char)value); }
void app_uart_set_divisor(unsigned char value) { divisor(value,0,saved_lcr); }
void app_uart_restore(void) { divisor(saved_dll,saved_dlm,saved_lcr); }
