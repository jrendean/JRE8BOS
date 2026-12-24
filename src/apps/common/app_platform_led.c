#include "driver_16550.h"
#include "driver_led_bank.h"
#include "platform.h"

#define UART16550_MCR_LED1 0x04
#define UART16550_MCR_LED2 0x08

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define UART16550_BASE 0xFE20

static unsigned char uart_mcr_read_hw(void) {
    return MMIO8(UART16550_BASE + UART16550_REG_MCR);
}

static void uart_mcr_write_hw(unsigned char value) {
    MMIO8(UART16550_BASE + UART16550_REG_MCR) = value;
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define UART16550_BASE_PORT 0x20

static void z80_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

static unsigned char uart_mcr_read_hw(void) {
    return z80_io_read_asm(UART16550_BASE_PORT + UART16550_REG_MCR);
}

static void uart_mcr_write_hw(unsigned char value) {
    z80_port_write(UART16550_BASE_PORT + UART16550_REG_MCR, value);
}
#endif

static unsigned char led_bank_read_hw(void) {
    return (unsigned char)(uart_mcr_read_hw() &
                           (UART16550_MCR_LED1 | UART16550_MCR_LED2));
}

static void led_bank_apply_hw(unsigned char state) {
    unsigned char mcr = uart_mcr_read_hw();
    unsigned char preserved = (unsigned char)(mcr &
        (unsigned char)~(UART16550_MCR_LED1 | UART16550_MCR_LED2));

    uart_mcr_write_hw((unsigned char)(preserved | state));
}

static const unsigned char led_masks[] = { UART16550_MCR_LED1, UART16550_MCR_LED2 };
static led_bank_driver_t led_driver;

void platform_led_init(void) {
    led_driver.count = 2;
    led_driver.masks = led_masks;
    led_driver.read = led_bank_read_hw;
    led_driver.apply = led_bank_apply_hw;
    led_driver.initial_state = led_bank_read_hw();
    led_bank_init(&led_driver);
}

unsigned char platform_led_count(void) {
    return led_bank_count(&led_driver);
}

void platform_led_set(unsigned char led, unsigned char on) {
    led_bank_set(&led_driver, led, on);
}
