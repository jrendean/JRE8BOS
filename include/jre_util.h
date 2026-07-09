#ifndef JRE_UTIL_H
#define JRE_UTIL_H

void jre_console_putc(char c);
void jre_console_puts(const char* s);
void jre_console_getline(char* buffer, int maxlen);
void jre_console_put_hex8(unsigned char value);
void jre_console_put_hex16(unsigned int value);
void jre_console_dump_byte(const char* name, unsigned char value);
void jre_console_dump_pair(const char* name, unsigned int value);
void jre_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length);

int jre_strcmp(const char* a, const char* b);
char* jre_strchr(char* s, char c);
unsigned int jre_strlen(const char* s);
char* jre_strncpy(char* dst, const char* src, unsigned int max_len);
void jre_strcopy(char* dst, const char* src, unsigned int max_len);
char jre_ascii_upper_char(char c);

int jre_tokenize(char* cmd, char* argv[], int max_args);
int jre_hex_digit_value(char c);
int jre_parse_hex_byte(const char* s, unsigned char* value);
int jre_parse_hex_word(const char* s, unsigned int* value);
int jre_parse_address_arg(const char* s, unsigned int* value);
int jre_parse_hex_byte_arg(const char* s, unsigned char* value);
int jre_parse_dec_u8_arg(const char* s, unsigned char* value);

#endif
