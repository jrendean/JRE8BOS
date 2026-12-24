#ifndef APP_TERMINAL_H
#define APP_TERMINAL_H
/* VI's 78x24 and EDIT's 80x25 surfaces mirror to ANSI serial and VERA. */
void app_terminal_serial(char);
void app_terminal_begin(void);
void app_terminal_end(void);
void app_terminal_goto(unsigned char,unsigned char);
void app_terminal_putc(char);
void app_terminal_cursor(unsigned char,unsigned char,unsigned char);
/* EDIT's DOS-style text roles: $61 white on blue, $C0 black on gray. */
void app_terminal_style(unsigned char);
#endif
