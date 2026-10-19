#include "driver_16550.h"
#if !defined(JRE8BOS_STAGE0)
#include "driver_vera_text.h"
#endif
#include "console.h"
#include "platform.h"

#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define UART16550_BASE    0xFE20
#define UART16550_MCR_RTS 0x02
#define PPI8255_1_BASE    0xFE40
#define PPI8255_2_BASE    0xFE50
#define VERA_BASE         0xFE60
#define VERA_SPI_DATA     0x1E
#define VERA_SPI_CTRL     0x1F
#define VERA_SPI_CS       0x01

static unsigned char uart_read_hw(void* context, unsigned char reg) {
    return MMIO8(*((unsigned int*)context) + reg);
}

static void uart_write_hw(void* context, unsigned char reg, unsigned char value) {
    MMIO8(*((unsigned int*)context) + reg) = value;
}

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif

static unsigned int uart_base_address;
static uart16550_driver_t terminal_driver;

static void vera_spi_set_cs(unsigned char level) {
    MMIO8(VERA_BASE + VERA_SPI_CTRL) = (unsigned char)(level ? VERA_SPI_CS : 0x00);
}

static unsigned char vera_spi_transfer(unsigned char value) {
    MMIO8(VERA_BASE + VERA_SPI_DATA) = value;
    return MMIO8(VERA_BASE + VERA_SPI_DATA);
}

static void vera_write_register_hw(void* context, unsigned char reg, unsigned char value) {
    MMIO8(*((unsigned int*)context) + reg) = value;
}

static unsigned char vera_read_register_hw(void* context, unsigned char reg) {
    return MMIO8(*((unsigned int*)context) + reg);
}

static unsigned int vera_base_address;
#if !defined(JRE8BOS_STAGE0)
static vera_text_driver_t vera_driver;
#endif

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

static void platform_configure_drivers(void) {
    uart_base_address = UART16550_BASE;
    terminal_driver.context = &uart_base_address;
    terminal_driver.read = uart_read_hw;
    terminal_driver.write = uart_write_hw;
    terminal_driver.divisor_lsb = 0x03;
    terminal_driver.divisor_msb = 0x00;
    terminal_driver.line_control = 0x03;
    terminal_driver.modem_control = UART16550_MCR_RTS;

    vera_base_address = VERA_BASE;
#if !defined(JRE8BOS_STAGE0)
    vera_driver.context = &vera_base_address;
    vera_driver.write_register = vera_write_register_hw;
    vera_driver.read_register = vera_read_register_hw;
    vera_driver.columns = 80;
    vera_driver.rows = 30;
    vera_driver.default_color = 0x0F;
    vera_driver.map_base = 0x0000;
    vera_driver.l0_config = 0x60;
    vera_driver.l0_tilebase = 0x78;
#endif
}

void platform_console_init(void) {
    platform_configure_drivers();
#if !defined(JRE8BOS_SYSTEM)
    uart16550_init(&terminal_driver);
#endif
}

char platform_console_getc(void) {
    return uart16550_getc(&terminal_driver);
}

#if defined(JRE8BOS_SYSTEM)
unsigned char platform_console_has_input(void) {
    return uart16550_has_rx(&terminal_driver);
}
#endif

void platform_console_putc(char c) {
    uart16550_putc(&terminal_driver, c);
}

/* The $FE40 and $FE50 8255 slots and their wiring are intentionally deferred. */
#if defined(JRE8BOS_SYSTEM)
void platform_input_adapter_init(void) {
}

unsigned char platform_input_adapter_ready(void) {
    return 0;
}

void platform_input_adapter_read_message(input_adapter_message_t* message) {
    if (message != 0) {
        message->type = 0;
        message->device = 0;
        message->value_lo = 0;
        message->value_hi = 0;
    }
}
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
void lcd_init(void) {
}

void lcd_putc(char c) {
    (void)c;
}

void lcd_clear(void) {
}

void lcd_goto(unsigned char x, unsigned char y) {
    (void)x;
    (void)y;
}

void lcd_printstring(const char* s) {
    (void)s;
}

void platform_led_init(void) {
}

unsigned char platform_led_count(void) {
    return 0;
}

void platform_led_set(unsigned char led, unsigned char on) {
    (void)led;
    (void)on;
}
#endif

#if !defined(JRE8BOS_STAGE0)
void vera_init(void) {
    platform_configure_drivers();
    vera_text_init(&vera_driver);
}

void vera_putc(char c) {
    vera_text_putc(&vera_driver, c);
}

void vera_clear(void) {
    vera_text_clear(&vera_driver);
}

#if !defined(JRE8BOS_SYSTEM)
void vera_setcolor(unsigned char color) {
    vera_text_set_color(&vera_driver, color);
}

void vera_setborder(unsigned char color) {
    platform_vera_write_reg(0x05, 0x00);
    platform_vera_write_reg(0x0C, color);
}
#endif

void vera_goto(unsigned char x, unsigned char y) {
    vera_text_set_cursor(&vera_driver, x, y);
}

unsigned char vera_get_cursor_x(void) {
    return vera_driver.cursor_x;
}

unsigned char vera_get_cursor_y(void) {
    return vera_driver.cursor_y;
}

#if !defined(JRE8BOS_SYSTEM)
void vera_printstring(const char* s) {
    vera_text_puts(&vera_driver, s);
}
#endif
#else
void vera_init(void) {
}

void vera_putc(char c) {
    (void)c;
}
#endif

void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    vera_write_register_hw(&vera_base_address, reg, value);
}

unsigned char platform_vera_read_reg(unsigned char reg) {
    return vera_read_register_hw(&vera_base_address, reg);
}

void platform_vera_write_data0_seq(const unsigned char* data, unsigned int length) {
    while (length != 0) {
        MMIO8(VERA_BASE + 0x03) = *data++;
        length--;
    }
}

void platform_spi_init(void) {
    vera_spi_set_cs(1);
    (void)vera_spi_transfer(0xFF);
}

#if defined(JRE8BOS_ROM)
void dump_registers(void) {
    console_puts("\r\n6502 platform\r\n");
    console_dump_byte("UART", UART16550_BASE & 0xFF);
    console_dump_byte("LCR", MMIO8(UART16550_BASE + UART16550_REG_LCR));
    console_dump_byte("MCR", MMIO8(UART16550_BASE + UART16550_REG_MCR));
    console_dump_byte("SPI", MMIO8(VERA_BASE + VERA_SPI_CTRL));
    console_puts("\r\n");
}
#elif defined(JRE8BOS_STAGE0)
void dump_registers(void) {
}
#endif
