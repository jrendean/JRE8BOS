#ifndef HAL_H
#define HAL_H

#ifdef __cplusplus
extern "C" {
#endif

void platform_console_init(void);
char platform_console_getc(void);
void platform_console_putc(char c);
void lcd_init(void);
void lcd_putc(char c);
void lcd_clear(void);
void lcd_goto(unsigned char x, unsigned char y);
void lcd_printstring(const char* s);
void vera_init(void);
void vera_putc(char c);
void vera_clear(void);
void vera_setcolor(unsigned char color);
void vera_setborder(unsigned char color);
void vera_goto(unsigned char x, unsigned char y);
void vera_printstring(const char* s);
void platform_vera_write_reg(unsigned char reg, unsigned char value);
unsigned char platform_vera_read_reg(unsigned char reg);
void platform_vera_write_data0_seq(const unsigned char* data, unsigned int length);
void dump_registers(void);
void platform_led_init(void);
unsigned char platform_led_count(void);
void platform_led_set(unsigned char led, unsigned char on);
void platform_spi_init(void);
void platform_ps2_keyboard_init(void);
unsigned char platform_ps2_keyboard_reset(void);
unsigned char platform_ps2_keyboard_read_scancode(unsigned char* scancode);
unsigned char platform_ps2_keyboard_read_char(char* c);
char platform_ps2_keyboard_getc(void);
void system_run_program(unsigned int address);

#ifdef __cplusplus
}
#endif

#endif
