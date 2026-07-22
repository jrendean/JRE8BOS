#ifndef CONSOLE_H
#define CONSOLE_H

void console_init(void);
void console_run(void);
#define CONSOLE_OUTPUT_SERIAL 0
#define CONSOLE_OUTPUT_VERA   1
#define CONSOLE_OUTPUT_BOTH   2
unsigned char console_set_output(unsigned char output);
unsigned char console_probe_vera(void);
unsigned char console_autodetect_output(void);
void console_putc(char c);
void console_puts(const char* s);
void console_getline(char* buffer, int maxlen);
void console_put_hex8(unsigned char value);
void console_put_hex16(unsigned int value);
void console_put_dec16(unsigned int value);
void console_put_dec32(unsigned long value);
#if !defined(JRE8BOS_SYSTEM)
void console_dump_byte(const char* name, unsigned char value);
void console_dump_pair(const char* name, unsigned int value);
#endif

#endif
