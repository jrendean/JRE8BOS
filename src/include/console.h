#ifndef CONSOLE_H
#define CONSOLE_H

void console_init(void);
void console_run(void);
void console_putc(char c);
void console_puts(const char* s);
void console_getline(char* buffer, int maxlen);
void console_put_hex8(unsigned char value);
void console_put_hex16(unsigned int value);
void console_dump_byte(const char* name, unsigned char value);
void console_dump_pair(const char* name, unsigned int value);

#endif
