#include "driver_16550.h"
#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
#include "driver_hd44780.h"
#include "driver_led_bank.h"
#endif
#if !defined(JRE8BOS_STAGE0)
#include "driver_vera_text.h"
#endif
#include "console.h"
#include "platform.h"

unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define UART16550_BASE_PORT 0x20

#define UART16550_MCR_RTS 0x02
#define UART16550_MCR_LED1 0x04
#define UART16550_MCR_LED2 0x08

#define LCD_PORT_A 0x40
#define SPI_PORT_B 0x41
#define SPI_PORT_C 0x42
#define LCD_CONTROL_PORT 0x43
#define INPUT_ADAPTER_CONTROL 0x81
#define INPUT_ADAPTER_LATCH 0x10
#define INPUT_ADAPTER_CLOCK 0x20
#define INPUT_ADAPTER_DATA  0x01
#define INPUT_ADAPTER_READY 0x02
#define INPUT_ADAPTER_DELAY_READS 8
#define VERA_BASE_PORT 0x60
#define VERA_SPI_DATA  0x1E
#define VERA_SPI_CTRL  0x1F
#define VERA_SPI_CS    0x01
#define LCD_ALL_OUTPUT 0x81
#define LCD_PORT_A_INPUT 0x91

#define LCD_ENABLE 0x0F
#define LCD_DISABLE 0x0E
#define LCD_READ 0x0D
#define LCD_WRITE 0x0C
#define LCD_COMMAND 0x0A
#define LCD_DATA 0x0B

static unsigned char uart16550_read_hw(void* context, unsigned char reg) {
    unsigned char base_port = *((unsigned char*)context);

    return z80_io_read_asm((unsigned char)(base_port + reg));
}

static void uart16550_write_hw(void* context, unsigned char reg, unsigned char value) {
    unsigned char base_port = *((unsigned char*)context);
    unsigned int port_and_value = ((unsigned int)(base_port + reg) << 8) | value;

    z80_io_write_asm(port_and_value);
}

static void z80_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

static void vera_spi_set_cs(unsigned char level) {
    z80_port_write((unsigned char)(VERA_BASE_PORT + VERA_SPI_CTRL),
                   (unsigned char)(level ? VERA_SPI_CS : 0x00));
}

static unsigned char vera_spi_transfer(unsigned char tx_byte) {
    z80_port_write((unsigned char)(VERA_BASE_PORT + VERA_SPI_DATA), tx_byte);
    return z80_io_read_asm((unsigned char)(VERA_BASE_PORT + VERA_SPI_DATA));
}

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
static void hd44780_bus_settle_hw(void) {
    (void)z80_io_read_asm(LCD_PORT_A);
    (void)z80_io_read_asm(LCD_PORT_A);
}

static void hd44780_bus_init_hw(void* context) {
    (void)context;
    z80_port_write(LCD_CONTROL_PORT, LCD_ALL_OUTPUT);
    z80_port_write(LCD_CONTROL_PORT, LCD_DISABLE);
    z80_port_write(LCD_CONTROL_PORT, LCD_WRITE);
    z80_port_write(LCD_CONTROL_PORT, LCD_COMMAND);
}

static void hd44780_write_nibble_hw(void* context, unsigned char rs, unsigned char nibble) {
    (void)context;
    z80_port_write(LCD_CONTROL_PORT, rs ? LCD_DATA : LCD_COMMAND);
    z80_port_write(LCD_CONTROL_PORT, LCD_WRITE);
    z80_port_write(LCD_PORT_A, (unsigned char)(nibble & 0x0f));
    hd44780_bus_settle_hw();
    z80_port_write(LCD_CONTROL_PORT, LCD_ENABLE);
    hd44780_bus_settle_hw();
    z80_port_write(LCD_CONTROL_PORT, LCD_DISABLE);
    hd44780_bus_settle_hw();
}

static unsigned char hd44780_read_status_hw(void* context) {
    unsigned char high_nibble;
    unsigned char low_nibble;

    (void)context;
    z80_port_write(LCD_CONTROL_PORT, LCD_PORT_A_INPUT);
    z80_port_write(LCD_CONTROL_PORT, LCD_COMMAND);
    z80_port_write(LCD_CONTROL_PORT, LCD_READ);
    hd44780_bus_settle_hw();

    z80_port_write(LCD_CONTROL_PORT, LCD_ENABLE);
    hd44780_bus_settle_hw();
    high_nibble = z80_io_read_asm(LCD_PORT_A);
    z80_port_write(LCD_CONTROL_PORT, LCD_DISABLE);
    hd44780_bus_settle_hw();

    z80_port_write(LCD_CONTROL_PORT, LCD_ENABLE);
    hd44780_bus_settle_hw();
    low_nibble = z80_io_read_asm(LCD_PORT_A);
    z80_port_write(LCD_CONTROL_PORT, LCD_DISABLE);
    hd44780_bus_settle_hw();

    z80_port_write(LCD_CONTROL_PORT, LCD_WRITE);
    z80_port_write(LCD_CONTROL_PORT, LCD_ALL_OUTPUT);
    z80_port_write(LCD_CONTROL_PORT, LCD_COMMAND);

    return (unsigned char)(((unsigned char)(high_nibble & 0x0f) << 4) |
                           (unsigned char)(low_nibble & 0x0f));
}

static void hd44780_delay_long_hw(void* context) {
    (void)context;
    volatile unsigned int delay;

    for (delay = 0; delay < 0x0800; delay++) {
    }
}
#endif

static unsigned char uart16550_base_port;
static uart16550_driver_t terminal_driver;
#if defined(JRE8BOS_SYSTEM)
static unsigned char input_adapter_port_shadow;
#endif
#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
static hd44780_driver_t lcd_driver;
#endif
static void vera_write_register_hw(void* context, unsigned char reg, unsigned char value) {
    unsigned char base_port = *((unsigned char*)context);

    z80_port_write((unsigned char)(base_port + reg), value);
}

static unsigned char vera_read_register_hw(void* context, unsigned char reg) {
    unsigned char base_port = *((unsigned char*)context);

    return z80_io_read_asm((unsigned char)(base_port + reg));
}

static unsigned char vera_base_port;
#if !defined(JRE8BOS_STAGE0)
static vera_text_driver_t vera_driver;
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
static void led_bank_apply_hw(unsigned char state) {
    unsigned char mcr = uart16550_read_register(&terminal_driver, UART16550_REG_MCR);
    unsigned char preserved = (unsigned char)(mcr & (unsigned char)~(UART16550_MCR_LED1 | UART16550_MCR_LED2));

    unsigned char final = (unsigned char)(preserved | state);

    uart16550_write_register(&terminal_driver, UART16550_REG_MCR, final);
}

static unsigned char led_bank_read_hw(void) {
    unsigned char mcr = uart16550_read_register(&terminal_driver, UART16550_REG_MCR);

    return (unsigned char)(mcr & (UART16550_MCR_LED1 | UART16550_MCR_LED2));
}

static const unsigned char led_masks[] = { UART16550_MCR_LED1, UART16550_MCR_LED2 };

static led_bank_driver_t led_driver;
#endif

static void platform_configure_drivers(void) {
    uart16550_base_port = UART16550_BASE_PORT;
    terminal_driver.context = &uart16550_base_port;
    terminal_driver.read = uart16550_read_hw;
    terminal_driver.write = uart16550_write_hw;
    terminal_driver.divisor_lsb = 0x03;
    terminal_driver.divisor_msb = 0x00;
    terminal_driver.line_control = 0x03;
    terminal_driver.modem_control = UART16550_MCR_RTS;

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
    lcd_driver.context = 0;
    lcd_driver.init_bus = hd44780_bus_init_hw;
    lcd_driver.write_nibble = hd44780_write_nibble_hw;
    lcd_driver.read_status = hd44780_read_status_hw;
    lcd_driver.delay_long = hd44780_delay_long_hw;
#endif

    vera_base_port = VERA_BASE_PORT;
#if !defined(JRE8BOS_STAGE0)
    vera_driver.context = &vera_base_port;
    vera_driver.write_register = vera_write_register_hw;
    vera_driver.read_register = vera_read_register_hw;
    vera_driver.columns = 80;
    vera_driver.rows = 30;
    vera_driver.default_color = 0x0F;
    vera_driver.map_base = 0x0000;
    vera_driver.l0_config = 0x60;
    vera_driver.l0_tilebase = 0x78;
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
    led_driver.count = 2;
    led_driver.masks = led_masks;
    led_driver.initial_state = 0;
    led_driver.read = led_bank_read_hw;
    led_driver.apply = led_bank_apply_hw;
#endif
}

void platform_console_init(void) {
    platform_configure_drivers();
    uart16550_init(&terminal_driver);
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

#if defined(JRE8BOS_SYSTEM)
static void input_adapter_commit(void) {
    z80_port_write(SPI_PORT_B, input_adapter_port_shadow);
}

static void input_adapter_set_line(unsigned char mask, unsigned char high) {
    if (high) {
        input_adapter_port_shadow |= mask;
    } else {
        input_adapter_port_shadow &= (unsigned char)~mask;
    }
    input_adapter_commit();
}

static void input_adapter_set_latch_hw(void* context, unsigned char high) {
    (void)context;
    input_adapter_set_line(INPUT_ADAPTER_LATCH, high);
}

static void input_adapter_set_clock_hw(void* context, unsigned char high) {
    (void)context;
    input_adapter_set_line(INPUT_ADAPTER_CLOCK, high);
}

static unsigned char input_adapter_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & INPUT_ADAPTER_DATA) != 0);
}

static unsigned char input_adapter_read_ready_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & INPUT_ADAPTER_READY) != 0);
}

static void input_adapter_delay_hw(void* context) {
    unsigned char delay;
    (void)context;

    for (delay = 0; delay < INPUT_ADAPTER_DELAY_READS; delay++) {
        (void)z80_io_read_asm(SPI_PORT_C);
    }
}

static input_adapter_driver_t input_adapter_driver = {
    0,
    input_adapter_set_latch_hw,
    input_adapter_set_clock_hw,
    input_adapter_read_data_hw,
    input_adapter_read_ready_hw,
    input_adapter_delay_hw
};

void platform_input_adapter_init(void) {
    z80_port_write(LCD_CONTROL_PORT, INPUT_ADAPTER_CONTROL);
    input_adapter_port_shadow = z80_io_read_asm(SPI_PORT_B);
    input_adapter_port_shadow &= (unsigned char)~(INPUT_ADAPTER_LATCH | INPUT_ADAPTER_CLOCK);
    input_adapter_commit();
    input_adapter_init(&input_adapter_driver);
}

unsigned char platform_input_adapter_ready(void) {
    return input_adapter_ready(&input_adapter_driver);
}

void platform_input_adapter_read_message(input_adapter_message_t* message) {
    input_adapter_read_message(&input_adapter_driver, message);
}
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
void lcd_init(void) {
    hd44780_init(&lcd_driver);
}

void lcd_putc(char c) {
    hd44780_putc(&lcd_driver, c);
}

void lcd_clear(void) {
    hd44780_clear(&lcd_driver);
}

void lcd_goto(unsigned char x, unsigned char y) {
    hd44780_set_cursor(&lcd_driver, x, y);
}

void lcd_printstring(const char* s) {
    hd44780_puts(&lcd_driver, s);
}
#endif

#if !defined(JRE8BOS_STAGE0)
void vera_init(void) {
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
    vera_driver.write_register(vera_driver.context, 0x05, 0x00);
    vera_driver.write_register(vera_driver.context, 0x0C, color);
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
#endif

void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    vera_write_register_hw(&vera_base_port, reg, value);
}

unsigned char platform_vera_read_reg(unsigned char reg) {
    return vera_read_register_hw(&vera_base_port, reg);
}

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
void platform_led_init(void) {
    led_bank_init(&led_driver);
}

unsigned char platform_led_count(void) {
    return led_bank_count(&led_driver);
}

void platform_led_set(unsigned char led, unsigned char on) {
    led_bank_set(&led_driver, led, on);
}
#endif

void platform_spi_init(void) {
    vera_spi_set_cs(1);
    (void)vera_spi_transfer(0xFF);
}

void system_run_program(unsigned int address) {
    void (*program)(void) = (void (*)(void))address;

    program();
}

#if defined(JRE8BOS_ROM)
void dump_registers(void) {
    console_puts("\r\nZ80 platform\r\n");
    console_dump_byte("UART", UART16550_BASE_PORT);
    console_dump_byte("LCR", uart16550_read_register(&terminal_driver, UART16550_REG_LCR));
    console_dump_byte("MCR", uart16550_read_register(&terminal_driver, UART16550_REG_MCR));
    console_puts("\r\n");
    console_dump_byte("PA", z80_io_read_asm(LCD_PORT_A));
    console_dump_byte("PB", z80_io_read_asm(SPI_PORT_B));
    console_dump_byte("PC", z80_io_read_asm(SPI_PORT_C));
    console_dump_byte("SPI", z80_io_read_asm((unsigned char)(VERA_BASE_PORT + VERA_SPI_CTRL)));
    console_puts("\r\n");
}
#endif
