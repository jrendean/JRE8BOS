#ifndef CONSOLE_H
#define CONSOLE_H

void console_init(void);
void console_putc(char c);
void console_puts(const char* s);
void console_getline(char* buffer, int maxlen);
void console_run(void);

#endif