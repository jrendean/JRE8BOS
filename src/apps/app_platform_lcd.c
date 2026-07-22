#include "driver_hd44780.h"
#include "platform.h"

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define VIA2_PORTA 0xFE21
#define VIA2_DDRA  0xFE23
#define PIN_LED 0x01
#define LCD_RS  0x02
#define LCD_RW  0x04
#define LCD_E1  0x08
#define LCD_D4  0x10
#define LCD_D5  0x20
#define LCD_D6  0x40
#define LCD_D7  0x80
#define LCD_DATA_MASK (LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7)
#define LCD_CTRL_MASK (LCD_RS | LCD_RW | LCD_E1)
#define LCD_OUTPUT_MASK (PIN_LED | LCD_CTRL_MASK | LCD_DATA_MASK)

static unsigned char via2_porta_shadow;

static void via2_porta_commit(void) {
    MMIO8(VIA2_PORTA) = via2_porta_shadow;
}

static void hd44780_bus_init_hw(void* context) {
    (void)context;
    via2_porta_shadow = MMIO8(VIA2_PORTA);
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
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define LCD_PORT_A 0x40
#define LCD_CONTROL_PORT 0x43
#define LCD_ALL_OUTPUT 0x81
#define LCD_PORT_A_INPUT 0x91
#define LCD_ENABLE 0x0F
#define LCD_DISABLE 0x0E
#define LCD_READ 0x0D
#define LCD_WRITE 0x0C
#define LCD_COMMAND 0x0A
#define LCD_DATA 0x0B

static void z80_port_write(unsigned char port, unsigned char value) {
    z80_io_write_asm(((unsigned int)port << 8) | value);
}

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
    volatile unsigned int delay;
    (void)context;

    for (delay = 0; delay < 0x0800; delay++) {
    }
}
#endif

static hd44780_driver_t lcd_driver;

static void app_lcd_configure(void) {
    lcd_driver.context = 0;
    lcd_driver.init_bus = hd44780_bus_init_hw;
    lcd_driver.write_nibble = hd44780_write_nibble_hw;
    lcd_driver.read_status = hd44780_read_status_hw;
    lcd_driver.delay_long = hd44780_delay_long_hw;
}

void lcd_init(void) {
    app_lcd_configure();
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
