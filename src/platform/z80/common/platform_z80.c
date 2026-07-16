#include "driver_16550.h"
#include "driver_hd44780.h"
#include "driver_led_bank.h"
#include "driver_ps2_keyboard.h"
#include "driver_vera_text.h"
#include "spi_gpio.h"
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

#define SPI_SCK  0x01
#define SPI_MOSI 0x02
#define SPI_CS   0x04
#define SPI_MISO 0x01
#define SPI_CD   0x02
#define SPI_WP   0x04

#define PS2_CLK_OUT  0x40
#define PS2_DATA_OUT 0x80
#define PS2_CLK_IN   0x04
#define PS2_DATA_IN  0x08
#define PS2_OUTPUT_MASK (PS2_CLK_OUT | PS2_DATA_OUT)

/* Set to 1 if CD/WP lines are physically wired on your adapter/board. */
#define SPI_HAS_CD 0
#define SPI_HAS_WP 0

static unsigned char spi_portb_shadow;
static unsigned char spi_bus_mode;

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

static void spi_portb_commit(void) {
    z80_port_write(SPI_PORT_B, spi_portb_shadow);
}

static void ps2_set_line_low_hw(unsigned char mask, unsigned char low) {
    if (low != 0) {
        spi_portb_shadow &= (unsigned char)~mask;
    } else {
        spi_portb_shadow |= mask;
    }
    spi_portb_commit();
}

static void spi_set_cs_hw(void* context, unsigned char level) {
    (void)context;
    spi_portb_shadow &= (unsigned char)~SPI_CS;
    if (level != 0) {
        spi_portb_shadow |= SPI_CS;
    }
    spi_portb_commit();
}

static void spi_set_clk_hw(void* context, unsigned char level) {
    (void)context;
    spi_portb_shadow &= (unsigned char)~SPI_SCK;
    if (level != 0) {
        spi_portb_shadow |= SPI_SCK;
    }
    spi_portb_commit();
}

static void spi_set_mosi_hw(void* context, unsigned char level) {
    (void)context;
    spi_portb_shadow &= (unsigned char)~SPI_MOSI;
    if (level != 0) {
        spi_portb_shadow |= SPI_MOSI;
    }
    spi_portb_commit();
}

static unsigned char spi_read_miso_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & SPI_MISO) != 0);
}

static void spi_delay_half_cycle_hw(void* context) {
    (void)context;
    (void)z80_io_read_asm(SPI_PORT_C);
    (void)z80_io_read_asm(SPI_PORT_C);
}

static void ps2_set_clock_low_hw(void* context, unsigned char low) {
    (void)context;
    ps2_set_line_low_hw(PS2_CLK_OUT, low);
}

static void ps2_set_data_low_hw(void* context, unsigned char low) {
    (void)context;
    ps2_set_line_low_hw(PS2_DATA_OUT, low);
}

static unsigned char ps2_read_clock_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & PS2_CLK_IN) != 0);
}

static unsigned char ps2_read_data_hw(void* context) {
    (void)context;
    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & PS2_DATA_IN) != 0);
}

static void ps2_delay_hw(void* context) {
    (void)context;
    (void)z80_io_read_asm(SPI_PORT_C);
    (void)z80_io_read_asm(SPI_PORT_C);
}

static void vera_spi_set_cs(unsigned char level) {
    z80_port_write((unsigned char)(VERA_BASE_PORT + VERA_SPI_CTRL),
                   (unsigned char)(level ? VERA_SPI_CS : 0x00));
}

static unsigned char vera_spi_transfer(unsigned char tx_byte) {
    z80_port_write((unsigned char)(VERA_BASE_PORT + VERA_SPI_DATA), tx_byte);
    return z80_io_read_asm((unsigned char)(VERA_BASE_PORT + VERA_SPI_DATA));
}

static spi_gpio_t spi_bus;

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

static unsigned char uart16550_base_port;
static uart16550_driver_t terminal_driver;
static hd44780_driver_t lcd_driver;
static ps2_keyboard_driver_t ps2_keyboard;

static void vera_write_register_hw(void* context, unsigned char reg, unsigned char value) {
    unsigned char base_port = *((unsigned char*)context);

    z80_port_write((unsigned char)(base_port + reg), value);
}

static unsigned char vera_read_register_hw(void* context, unsigned char reg) {
    unsigned char base_port = *((unsigned char*)context);

    return z80_io_read_asm((unsigned char)(base_port + reg));
}

static unsigned char vera_base_port;
static vera_text_driver_t vera_driver;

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

static void platform_configure_drivers(void) {
    spi_bus_mode = PLATFORM_SPI_BUS_VERA;

    spi_bus.context = 0;
    spi_bus.set_cs = spi_set_cs_hw;
    spi_bus.set_clk = spi_set_clk_hw;
    spi_bus.set_mosi = spi_set_mosi_hw;
    spi_bus.read_miso = spi_read_miso_hw;
    spi_bus.delay_half_cycle = spi_delay_half_cycle_hw;

    ps2_keyboard.context = 0;
    ps2_keyboard.set_clock_low = ps2_set_clock_low_hw;
    ps2_keyboard.set_data_low = ps2_set_data_low_hw;
    ps2_keyboard.read_clock = ps2_read_clock_hw;
    ps2_keyboard.read_data = ps2_read_data_hw;
    ps2_keyboard.delay = ps2_delay_hw;

    uart16550_base_port = UART16550_BASE_PORT;
    terminal_driver.context = &uart16550_base_port;
    terminal_driver.read = uart16550_read_hw;
    terminal_driver.write = uart16550_write_hw;
    terminal_driver.divisor_lsb = 0x03;
    terminal_driver.divisor_msb = 0x00;
    terminal_driver.line_control = 0x03;
    terminal_driver.modem_control = UART16550_MCR_RTS;

    lcd_driver.context = 0;
    lcd_driver.init_bus = hd44780_bus_init_hw;
    lcd_driver.write_nibble = hd44780_write_nibble_hw;
    lcd_driver.read_status = hd44780_read_status_hw;
    lcd_driver.delay_long = hd44780_delay_long_hw;

    vera_base_port = VERA_BASE_PORT;
    vera_driver.context = &vera_base_port;
    vera_driver.write_register = vera_write_register_hw;
    vera_driver.read_register = vera_read_register_hw;
    vera_driver.columns = 80;
    vera_driver.rows = 30;
    vera_driver.default_color = 0x0F;
    vera_driver.map_base = 0x0000;
    vera_driver.l0_config = 0x60;
    vera_driver.l0_tilebase = 0x78;

    led_driver.count = 2;
    led_driver.masks = led_masks;
    led_driver.initial_state = 0;
    led_driver.read = led_bank_read_hw;
    led_driver.apply = led_bank_apply_hw;
}

void platform_console_init(void) {
    platform_configure_drivers();
    uart16550_init(&terminal_driver);
}

char platform_console_getc(void) {
    return uart16550_getc(&terminal_driver);
}

void platform_console_putc(char c) {
    uart16550_putc(&terminal_driver, c);
}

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

void vera_init(void) {
    vera_text_init(&vera_driver);
}

void vera_putc(char c) {
    vera_text_putc(&vera_driver, c);
}

void vera_clear(void) {
    vera_text_clear(&vera_driver);
}

void vera_setcolor(unsigned char color) {
    vera_text_set_color(&vera_driver, color);
}

void vera_setborder(unsigned char color) {
    vera_driver.write_register(vera_driver.context, 0x05, 0x00);
    vera_driver.write_register(vera_driver.context, 0x0C, color);
}

void vera_goto(unsigned char x, unsigned char y) {
    vera_text_set_cursor(&vera_driver, x, y);
}

void vera_printstring(const char* s) {
    vera_text_puts(&vera_driver, s);
}

void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    vera_write_register_hw(&vera_base_port, reg, value);
}

unsigned char platform_vera_read_reg(unsigned char reg) {
    return vera_read_register_hw(&vera_base_port, reg);
}

void platform_led_init(void) {
    led_bank_init(&led_driver);
}

unsigned char platform_led_count(void) {
    return led_bank_count(&led_driver);
}

void platform_led_set(unsigned char led, unsigned char on) {
    led_bank_set(&led_driver, led, on);
}

void platform_spi_init(void) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        vera_spi_set_cs(1);
        (void)vera_spi_transfer(0xFF);
        return;
    }

    z80_port_write(LCD_CONTROL_PORT, LCD_ALL_OUTPUT);
    spi_portb_shadow = z80_io_read_asm(SPI_PORT_B);
    spi_portb_shadow &= (unsigned char)~(SPI_SCK | SPI_MOSI);
    spi_portb_shadow |= (unsigned char)(SPI_CS | PS2_OUTPUT_MASK);
    spi_portb_commit();

    spi_gpio_init(&spi_bus);
}

unsigned char platform_spi_transfer(unsigned char tx_byte) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        return vera_spi_transfer(tx_byte);
    }

    return spi_gpio_transfer(&spi_bus, tx_byte);
}

void platform_spi_set_cs(unsigned char level) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        vera_spi_set_cs(level ? 1 : 0);
        return;
    }

    spi_gpio_set_cs(&spi_bus, level ? 1 : 0);
}

unsigned char platform_spi_select_bus(unsigned char bus) {
    if (bus != PLATFORM_SPI_BUS_GPIO && bus != PLATFORM_SPI_BUS_VERA) {
        return 0;
    }

    spi_bus_mode = bus;
    platform_spi_init();
    return 1;
}

unsigned char platform_spi_get_bus(void) {
    return spi_bus_mode;
}

unsigned char platform_spi_has_card_detect(void) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        return 0;
    }

    return SPI_HAS_CD;
}

unsigned char platform_spi_has_write_protect(void) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        return 0;
    }

    return SPI_HAS_WP;
}

unsigned char platform_spi_card_detect(void) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        return 1;
    }

    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & SPI_CD) == 0);
}

unsigned char platform_spi_write_protect(void) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        return 0;
    }

    return (unsigned char)((z80_io_read_asm(SPI_PORT_C) & SPI_WP) == 0);
}

unsigned char platform_spi_raw_inputs(void) {
    if (spi_bus_mode == PLATFORM_SPI_BUS_VERA) {
        return z80_io_read_asm((unsigned char)(VERA_BASE_PORT + VERA_SPI_CTRL));
    }

    return z80_io_read_asm(SPI_PORT_C);
}

void platform_ps2_keyboard_init(void) {
    platform_configure_drivers();
    z80_port_write(LCD_CONTROL_PORT, LCD_ALL_OUTPUT);
    spi_portb_shadow = z80_io_read_asm(SPI_PORT_B);
    spi_portb_shadow |= PS2_OUTPUT_MASK;
    spi_portb_commit();
    ps2_keyboard_init(&ps2_keyboard);
}

unsigned char platform_ps2_keyboard_reset(void) {
    platform_ps2_keyboard_init();
    return ps2_keyboard_send_command(&ps2_keyboard, 0xFF);
}

unsigned char platform_ps2_keyboard_read_scancode(unsigned char* scancode) {
    return ps2_keyboard_read_scancode(&ps2_keyboard, scancode);
}

unsigned char platform_ps2_keyboard_read_char(char* c) {
    return ps2_keyboard_read_char(&ps2_keyboard, c);
}

char platform_ps2_keyboard_getc(void) {
    return ps2_keyboard_getc(&ps2_keyboard);
}

void system_run_program(unsigned int address) {
    void (*program)(void) = (void (*)(void))address;

    program();
}

void dump_registers(void) {
    console_puts("\r\nZ80 platform\r\n");
    console_dump_byte("UART", UART16550_BASE_PORT);
    console_dump_byte("LCR", uart16550_read_register(&terminal_driver, UART16550_REG_LCR));
    console_dump_byte("MCR", uart16550_read_register(&terminal_driver, UART16550_REG_MCR));
    console_puts("\r\n");
    console_dump_byte("PA", z80_io_read_asm(LCD_PORT_A));
    console_dump_byte("PB", z80_io_read_asm(SPI_PORT_B));
    console_dump_byte("PC", z80_io_read_asm(SPI_PORT_C));
    console_dump_byte("SPI", spi_bus_mode);
    console_puts("\r\n");
}
