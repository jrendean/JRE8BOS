#include "driver_6551.h"
#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
#include "driver_hd44780.h"
#include "driver_led_bank.h"
#endif
#if !defined(JRE8BOS_STAGE0)
#include "driver_vera_text.h"
#endif
#include "console.h"
#include "platform.h"

#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define VIA1_PORTB 0xFE00
#define VIA1_DDRB  0xFE02
#define VIA2_PORTA 0xFE21
#define VIA2_DDRA  0xFE23
#define VIA2_PORTB 0xFE20
#define VIA2_DDRB  0xFE22
#define INPUT_ADAPTER_LATCH 0x02
#define INPUT_ADAPTER_CLOCK 0x04
#define INPUT_ADAPTER_DATA  0x08
#define INPUT_ADAPTER_READY 0x10
#define INPUT_ADAPTER_DELAY_LOOPS 96
#define ACIA1_DATA    0xFE40
#define ACIA1_STATUS  0xFE41
#define ACIA1_COMMAND 0xFE42
#define ACIA1_CONTROL 0xFE43
#define VERA_BASE     0xFE60
#define VERA_SPI_DATA 0x1E
#define VERA_SPI_CTRL 0x1F
#define VERA_SPI_CS   0x01

#define PIN_LED 0x01
#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
#define LCD_RS  0x02
#define LCD_RW  0x04
#define LCD_E1  0x08
#define LCD_D4  0x10
#define LCD_D5  0x20
#define LCD_D6  0x40
#define LCD_D7  0x80
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
#define LCD_DATA_MASK (LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7)
#define LCD_CTRL_MASK (LCD_RS | LCD_RW | LCD_E1)
#define LCD_OUTPUT_MASK (PIN_LED | LCD_CTRL_MASK | LCD_DATA_MASK)
#endif

#define ACIA_PARITY_DISABLE          0x00
#define ACIA_ECHO_ENABLE             0x10
#define ACIA_TX_INT_DISABLE_RTS_LOW  0x08
#define ACIA_RX_INT_DISABLE          0x02
#define ACIA_DTR_LOW                 0x01
#define ACIA_STOP_BITS_1             0x00
#define ACIA_DATA_BITS_8             0x00
#define ACIA_CLOCK_INT               0x10
#define ACIA_BAUD_19200              0x0F
#define ACIA_STATUS_TX_EMPTY         0x10
#define ACIA_STATUS_RX_FULL          0x08

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(push, "HIGHBSS")
#endif

static unsigned char via2_porta_shadow;
static unsigned char via1_portb_shadow;
#if defined(JRE8BOS_SYSTEM)
static unsigned char input_adapter_port_shadow;
#endif

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(pop)
#endif

static unsigned char acia6551_read_hw(void* context, unsigned char reg) {
    unsigned int base_address = *((unsigned int*)context);

    return MMIO8(base_address + reg);
}

static void acia6551_write_hw(void* context, unsigned char reg, unsigned char value) {
    unsigned int base_address = *((unsigned int*)context);

    MMIO8(base_address + reg) = value;
}

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(push, "HIGHBSS")
#endif

static unsigned int acia6551_base_address;
static acia6551_driver_t terminal_driver;

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(pop)
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
static void via2_porta_commit(void) {
    MMIO8(VIA2_PORTA) = via2_porta_shadow;
}
#endif

static void vera_spi_set_cs(unsigned char level) {
    MMIO8(VERA_BASE + VERA_SPI_CTRL) = (unsigned char)(level ? VERA_SPI_CS : 0x00);
}

static unsigned char vera_spi_transfer(unsigned char tx_byte) {
    MMIO8(VERA_BASE + VERA_SPI_DATA) = tx_byte;
    return MMIO8(VERA_BASE + VERA_SPI_DATA);
}

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
static void hd44780_bus_init_hw(void* context) {
    (void)context;
    MMIO8(VIA2_DDRA) |= LCD_OUTPUT_MASK;
    via2_porta_shadow &= (unsigned char)~(LCD_CTRL_MASK | LCD_DATA_MASK);
    via2_porta_commit();
}

static void hd44780_write_nibble_hw(void* context, unsigned char rs, unsigned char nibble) {
    (void)context;
    via2_porta_shadow &= (unsigned char)~(LCD_CTRL_MASK | LCD_DATA_MASK);
    via2_porta_shadow |= (unsigned char)((nibble << 4) & LCD_DATA_MASK);
    if (rs) {
        via2_porta_shadow |= LCD_RS;
    }

    via2_porta_commit();
    via2_porta_shadow |= LCD_E1;
    via2_porta_commit();
    via2_porta_shadow &= (unsigned char)~LCD_E1;
    via2_porta_commit();
}

static unsigned char hd44780_read_status_hw(void* context) {
    unsigned char high_nibble;
    unsigned char low_nibble;

    (void)context;
    MMIO8(VIA2_DDRA) = (unsigned char)((MMIO8(VIA2_DDRA) & (unsigned char)~LCD_DATA_MASK) |
                                       (PIN_LED | LCD_CTRL_MASK));

    via2_porta_shadow &= (unsigned char)~LCD_CTRL_MASK;
    via2_porta_shadow |= LCD_RW;
    via2_porta_commit();

    via2_porta_shadow |= LCD_E1;
    via2_porta_commit();
    high_nibble = MMIO8(VIA2_PORTA);
    via2_porta_shadow &= (unsigned char)~LCD_E1;
    via2_porta_commit();

    via2_porta_shadow |= LCD_E1;
    via2_porta_commit();
    low_nibble = MMIO8(VIA2_PORTA);
    via2_porta_shadow &= (unsigned char)~LCD_E1;
    via2_porta_commit();

    via2_porta_shadow &= (unsigned char)~LCD_RW;
    via2_porta_commit();
    MMIO8(VIA2_DDRA) |= LCD_DATA_MASK;

    return (unsigned char)((unsigned char)((high_nibble >> 4) << 4) |
                           (unsigned char)(low_nibble >> 4));
}

static void hd44780_delay_long_hw(void* context) {
    volatile unsigned int delay;
    (void)context;

    for (delay = 0; delay < 0x1000; delay++) {
    }
}

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(push, "HIGHBSS")
#endif

static hd44780_driver_t lcd_driver;

#if defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif
#endif

static void vera_write_register_hw(void* context, unsigned char reg, unsigned char value) {
    unsigned int base_address = *((unsigned int*)context);

    MMIO8(base_address + reg) = value;
}

static unsigned char vera_read_register_hw(void* context, unsigned char reg) {
    unsigned int base_address = *((unsigned int*)context);

    return MMIO8(base_address + reg);
}

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(push, "HIGHBSS")
#endif

static unsigned int vera_base_address;
#if !defined(JRE8BOS_STAGE0)
static vera_text_driver_t vera_driver;
#endif

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(pop)
#endif

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
static void led_bank_apply_hw(unsigned char state) {
    MMIO8(VIA2_DDRA) |= PIN_LED;
    via2_porta_shadow &= (unsigned char)~PIN_LED;
    via2_porta_shadow |= (unsigned char)(state & PIN_LED);
    via2_porta_commit();
}

static unsigned char led_bank_read_hw(void) {
    return (unsigned char)(via2_porta_shadow & PIN_LED);
}

static const unsigned char led_masks[] = { PIN_LED };

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(push, "HIGHBSS")
#endif

static led_bank_driver_t led_driver;

#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0)
#pragma bss-name(pop)
#endif
#endif

static void platform_configure_drivers(void) {
    via1_portb_shadow = MMIO8(VIA1_PORTB);
    via2_porta_shadow = MMIO8(VIA2_PORTA);

    acia6551_base_address = ACIA1_DATA;
    terminal_driver.context = &acia6551_base_address;
    terminal_driver.read = acia6551_read_hw;
    terminal_driver.write = acia6551_write_hw;
    terminal_driver.command = (unsigned char)(ACIA_PARITY_DISABLE |
                                              ACIA_ECHO_ENABLE |
                                              ACIA_TX_INT_DISABLE_RTS_LOW |
                                              ACIA_RX_INT_DISABLE |
                                              ACIA_DTR_LOW);
    terminal_driver.control = (unsigned char)(ACIA_STOP_BITS_1 |
                                              ACIA_DATA_BITS_8 |
                                              ACIA_CLOCK_INT |
                                              ACIA_BAUD_19200);

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
    lcd_driver.context = 0;
    lcd_driver.init_bus = hd44780_bus_init_hw;
    lcd_driver.write_nibble = hd44780_write_nibble_hw;
    lcd_driver.read_status = hd44780_read_status_hw;
    lcd_driver.delay_long = hd44780_delay_long_hw;
#endif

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

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
    led_driver.count = 1;
    led_driver.masks = led_masks;
    led_driver.initial_state = 0;
    led_driver.read = led_bank_read_hw;
    led_driver.apply = led_bank_apply_hw;
#endif

}

void platform_console_init(void) {
    platform_configure_drivers();
    acia6551_init(&terminal_driver);
}

char platform_console_getc(void) {
    return acia6551_getc(&terminal_driver);
}

#if defined(JRE8BOS_SYSTEM)
unsigned char platform_console_has_input(void) {
    return acia6551_has_rx(&terminal_driver);
}
#endif

void platform_console_putc(char c) {
    acia6551_putc(&terminal_driver, c);
}

#if defined(JRE8BOS_SYSTEM)
static void input_adapter_commit(void) {
    MMIO8(VIA2_PORTB) = input_adapter_port_shadow;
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
    return (unsigned char)((MMIO8(VIA2_PORTB) & INPUT_ADAPTER_DATA) != 0);
}

static unsigned char input_adapter_read_ready_hw(void* context) {
    (void)context;
    return (unsigned char)((MMIO8(VIA2_PORTB) & INPUT_ADAPTER_READY) != 0);
}

static void input_adapter_delay_hw(void* context) {
    volatile unsigned char delay;
    (void)context;

    for (delay = 0; delay < INPUT_ADAPTER_DELAY_LOOPS; delay++) {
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
    input_adapter_port_shadow = MMIO8(VIA2_PORTB);
    input_adapter_port_shadow &= (unsigned char)~(INPUT_ADAPTER_LATCH | INPUT_ADAPTER_CLOCK);
    input_adapter_commit();
    MMIO8(VIA2_DDRB) = (unsigned char)((MMIO8(VIA2_DDRB) |
                                        INPUT_ADAPTER_LATCH |
                                        INPUT_ADAPTER_CLOCK) &
                                       (unsigned char)~(INPUT_ADAPTER_DATA |
                                                        INPUT_ADAPTER_READY));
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
    platform_configure_drivers();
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

#if !defined(JRE8BOS_ROM) && !defined(JRE8BOS_STAGE0) && !defined(JRE8BOS_SYSTEM)
void platform_led_init(void) {
    platform_configure_drivers();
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

#if defined(JRE8BOS_ROM)
void dump_registers(void) {
    console_puts("\r\n6502 platform\r\n");
    console_dump_byte("V1B", MMIO8(VIA1_PORTB));
    console_dump_byte("D1B", MMIO8(VIA1_DDRB));
    console_dump_byte("V2A", MMIO8(VIA2_PORTA));
    console_dump_byte("D2A", MMIO8(VIA2_DDRA));
    console_puts("\r\n");
    console_dump_byte("ACIAS", MMIO8(ACIA1_STATUS));
    console_dump_byte("ACIAC", MMIO8(ACIA1_CONTROL));
    console_dump_byte("SPI", MMIO8(VERA_BASE + VERA_SPI_CTRL));
    console_puts("\r\n");
}
#elif defined(JRE8BOS_STAGE0)
void dump_registers(void) {
}
#endif
