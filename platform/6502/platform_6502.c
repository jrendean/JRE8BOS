#include "driver_6551.h"
#include "driver_hd44780.h"
#include "driver_led_bank.h"
#include "console.h"
#include "platform.h"

void __fastcall__ capture_registers_asm(void);

extern unsigned char mos6502_reg_a;
extern unsigned char mos6502_reg_x;
extern unsigned char mos6502_reg_y;
extern unsigned char mos6502_reg_p;
extern unsigned char mos6502_reg_sp;

#define MMIO8(address) (*((volatile unsigned char*)(address)))

#define VIA2_PORTA 0xFE21
#define VIA2_DDRA  0xFE23
#define ACIA1_DATA    0xFE40
#define ACIA1_STATUS  0xFE41
#define ACIA1_COMMAND 0xFE42
#define ACIA1_CONTROL 0xFE43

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

static unsigned char via2_porta_shadow;

static unsigned char acia6551_read_hw(void* context, unsigned char reg) {
    unsigned int base_address = *((unsigned int*)context);

    return MMIO8(base_address + reg);
}

static void acia6551_write_hw(void* context, unsigned char reg, unsigned char value) {
    unsigned int base_address = *((unsigned int*)context);

    MMIO8(base_address + reg) = value;
}

static unsigned int acia6551_base_address = ACIA1_DATA;

static acia6551_driver_t terminal_driver = {
    &acia6551_base_address,
    acia6551_read_hw,
    acia6551_write_hw,
    (unsigned char)(ACIA_PARITY_DISABLE |
                    ACIA_ECHO_ENABLE |
                    ACIA_TX_INT_DISABLE_RTS_LOW |
                    ACIA_RX_INT_DISABLE |
                    ACIA_DTR_LOW),
    (unsigned char)(ACIA_STOP_BITS_1 |
                    ACIA_DATA_BITS_8 |
                    ACIA_CLOCK_INT |
                    ACIA_BAUD_19200)
};

static void via2_porta_commit(void) {
    MMIO8(VIA2_PORTA) = via2_porta_shadow;
}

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

static hd44780_driver_t lcd_driver = {
    0,
    hd44780_bus_init_hw,
    hd44780_write_nibble_hw,
    hd44780_read_status_hw,
    hd44780_delay_long_hw
};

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

static led_bank_driver_t led_driver = {
    1,
    led_masks,
    0,
    led_bank_read_hw,
    led_bank_apply_hw
};

void platform_console_init(void) {
    acia6551_init(&terminal_driver);
}

char platform_console_getc(void) {
    return acia6551_getc(&terminal_driver);
}

void platform_console_putc(char c) {
    acia6551_putc(&terminal_driver, c);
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

void platform_led_init(void) {
    led_bank_init(&led_driver);
}

unsigned char platform_led_count(void) {
    return led_bank_count(&led_driver);
}

void platform_led_set(unsigned char led, unsigned char on) {
    led_bank_set(&led_driver, led, on);
}

void system_run_program(unsigned int address) {
    void (*program)(void) = (void (*)(void))address;

    program();
}

void dump_registers(void) {
    capture_registers_asm();

    console_puts("\r\n6502 registers\r\n");
    console_dump_byte("A", mos6502_reg_a);
    console_dump_byte("X", mos6502_reg_x);
    console_dump_byte("Y", mos6502_reg_y);
    console_dump_byte("P", mos6502_reg_p);
    console_dump_byte("SP", mos6502_reg_sp);
    console_puts("\r\n");
}
