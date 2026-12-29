#ifndef APP_LCD_H
#define APP_LCD_H
/* Rebind a transient overlay to an initialized display without clearing it.
 * The checked adapter stops bus writes after a busy timeout. */
void app_lcd_attach(void);
unsigned char app_lcd_ok(void);
#endif
