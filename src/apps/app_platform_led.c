#include "driver_led_bank.h"
#include "platform.h"

#if defined(_6502)
/* Reserved until the 8255 is installed. */
void platform_led_init(void) {
}

unsigned char platform_led_count(void) {
    return 0;
}

void platform_led_set(unsigned char led, unsigned char on) {
    (void)led;
    (void)on;
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define UART16550_BASE_PORT 0x20
#define UART16550_REG_MCR 4
#define UART16550_MCR_LED1 0x04
#define UART16550_MCR_LED2 0x08

static void z80_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

static unsigned char led_bank_read_hw(void) {
    return (unsigned char)(z80_io_read_asm(UART16550_BASE_PORT + UART16550_REG_MCR) &
                           (UART16550_MCR_LED1 | UART16550_MCR_LED2));
}

static void led_bank_apply_hw(unsigned char state) {
    unsigned char mcr = z80_io_read_asm(UART16550_BASE_PORT + UART16550_REG_MCR);
    unsigned char preserved = (unsigned char)(mcr &
        (unsigned char)~(UART16550_MCR_LED1 | UART16550_MCR_LED2));

    z80_port_write(UART16550_BASE_PORT + UART16550_REG_MCR,
                   (unsigned char)(preserved | state));
}

static const unsigned char led_masks[] = { UART16550_MCR_LED1, UART16550_MCR_LED2 };
static led_bank_driver_t led_driver;

void platform_led_init(void) {
    led_driver.count = 2;
    led_driver.masks = led_masks;
    led_driver.initial_state = 0;
    led_driver.read = led_bank_read_hw;
    led_driver.apply = led_bank_apply_hw;
    led_bank_init(&led_driver);
}

unsigned char platform_led_count(void) {
    return led_bank_count(&led_driver);
}

void platform_led_set(unsigned char led, unsigned char on) {
    led_bank_set(&led_driver, led, on);
}
#endif
