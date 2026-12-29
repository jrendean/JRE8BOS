#include "driver_hd44780.h"
#include "platform.h"

#define PPI_PORT_A 0
#define PPI_CONTROL 3

#define LCD_BUS_OUTPUT 0x81
#define LCD_BUS_INPUT  0x91
#define LCD_ENABLE     0x0F
#define LCD_DISABLE    0x0E
#define LCD_READ       0x0D
#define LCD_WRITE      0x0C
#define LCD_COMMAND    0x0A
#define LCD_DATA       0x0B

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define PPI8255_BASE 0xFE40

static unsigned char ppi_read_hw(unsigned char reg) {
    return MMIO8(PPI8255_BASE + reg);
}

static void ppi_write_hw(unsigned char reg, unsigned char value) {
    MMIO8(PPI8255_BASE + reg) = value;
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define PPI8255_BASE 0x40

static unsigned char ppi_read_hw(unsigned char reg) {
    return z80_io_read_asm((unsigned char)(PPI8255_BASE + reg));
}

static void ppi_write_hw(unsigned char reg, unsigned char value) {
    z80_io_write_asm(((unsigned int)(PPI8255_BASE + reg) << 8) | value);
}
#endif

static void hd44780_bus_settle_hw(void) {
    (void)ppi_read_hw(PPI_PORT_A);
    (void)ppi_read_hw(PPI_PORT_A);
}

static void hd44780_bus_init_hw(void* context) {
    (void)context;
    ppi_write_hw(PPI_CONTROL, LCD_BUS_OUTPUT);
    ppi_write_hw(PPI_CONTROL, LCD_DISABLE);
    ppi_write_hw(PPI_CONTROL, LCD_WRITE);
    ppi_write_hw(PPI_CONTROL, LCD_COMMAND);
}

#ifdef APP_LCD_CHECKED
#include "app_lcd.h"
static unsigned char busy_reads,failed;
unsigned char app_lcd_ok(void) { return !failed; }
#endif
static void hd44780_write_nibble_hw(void* context, unsigned char rs, unsigned char nibble) {
    (void)context;
#ifdef APP_LCD_CHECKED
    if(failed) return;
#endif
    ppi_write_hw(PPI_CONTROL, rs ? LCD_DATA : LCD_COMMAND);
    ppi_write_hw(PPI_CONTROL, LCD_WRITE);
    ppi_write_hw(PPI_PORT_A, (unsigned char)(nibble & 0x0F));
    hd44780_bus_settle_hw();
    ppi_write_hw(PPI_CONTROL, LCD_ENABLE);
    hd44780_bus_settle_hw();
    ppi_write_hw(PPI_CONTROL, LCD_DISABLE);
    hd44780_bus_settle_hw();
}

static unsigned char hd44780_read_status_hw(void* context) {
    unsigned char high_nibble;
    unsigned char low_nibble;

    (void)context;
    ppi_write_hw(PPI_CONTROL, LCD_BUS_INPUT);
    ppi_write_hw(PPI_CONTROL, LCD_COMMAND);
    ppi_write_hw(PPI_CONTROL, LCD_READ);
    hd44780_bus_settle_hw();
    ppi_write_hw(PPI_CONTROL, LCD_ENABLE);
    hd44780_bus_settle_hw();
    high_nibble = ppi_read_hw(PPI_PORT_A);
    ppi_write_hw(PPI_CONTROL, LCD_DISABLE);
    hd44780_bus_settle_hw();
    ppi_write_hw(PPI_CONTROL, LCD_ENABLE);
    hd44780_bus_settle_hw();
    low_nibble = ppi_read_hw(PPI_PORT_A);
    ppi_write_hw(PPI_CONTROL, LCD_DISABLE);
    hd44780_bus_settle_hw();
    ppi_write_hw(PPI_CONTROL, LCD_WRITE);
    ppi_write_hw(PPI_CONTROL, LCD_BUS_OUTPUT);
    ppi_write_hw(PPI_CONTROL, LCD_COMMAND);

#ifdef APP_LCD_CHECKED
    /* Release both driver polling loops on a disconnected, busy-high bus.
     * A completed status read always restores the PPI direction first. */
    if(high_nibble&8) {
        if(!++busy_reads) failed=1;
    } else busy_reads=0;
    if(failed) return 0;
#endif
    return (unsigned char)(((unsigned char)(high_nibble & 0x0F) << 4) |
                           (unsigned char)(low_nibble & 0x0F));
}

static void hd44780_delay_long_hw(void* context) {
    volatile unsigned int delay;
    (void)context;

    for (delay = 0; delay < 0x0800; delay++) {
    }
}

static hd44780_driver_t lcd_driver;

static void app_lcd_configure(void) {
    lcd_driver.context = 0;
    lcd_driver.init_bus = hd44780_bus_init_hw;
    lcd_driver.write_nibble = hd44780_write_nibble_hw;
    lcd_driver.read_status = hd44780_read_status_hw;
    lcd_driver.delay_long = hd44780_delay_long_hw;
}

#ifdef APP_LCD_CHECKED
void app_lcd_attach(void) {
    busy_reads=failed=0;
    app_lcd_configure();
}
#endif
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
