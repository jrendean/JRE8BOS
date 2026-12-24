#ifndef SYS_UTIL_H
#define SYS_UTIL_H

/* Lexical, case-preserving path normalization. Inputs must not alias output;
 * drive/current-directory policy belongs to the resident OS adapters. */
unsigned char sys_path_normalize(char* out, unsigned int max_len,
                                 const char* base, const char* path);

/*
 * Resident utility routines intentionally exported through the OS vector table.
 * Do not blindly replace these with libc calls: on current toolchains memcpy and
 * memset are linked separately, while strcmp/strlen/strchr/strncpy are not free
 * and were larger on 6502 when aliased through the vector table. The selected
 * 6502 resident build uses original native strcmp/strchr/strlen implementations;
 * this C interface and the portable implementations remain the reference.
 */
int sys_strcmp(const char* a, const char* b);
char* sys_strchr(char* s, char c);
unsigned int sys_strlen(const char* s);
char* sys_strncpy(char* dst, const char* src, unsigned int max_len);
void sys_strcopy(char* dst, const char* src, unsigned int max_len);
char sys_ascii_upper_char(char c);
unsigned char sys_has_wildcard(const char* s);
unsigned char sys_wildcard_match(const char* pattern, const char* text);

int sys_tokenize(char* cmd, char* argv[], int max_args);
int sys_hex_digit_value(char c);
int sys_parse_hex_byte(const char* s, unsigned char* value);
int sys_parse_hex_word(const char* s, unsigned int* value);
int sys_parse_address_arg(const char* s, unsigned int* value);
int sys_parse_hex_byte_arg(const char* s, unsigned char* value);
int sys_parse_dec_u8_arg(const char* s, unsigned char* value);
int sys_parse_number_arg(const char* s, unsigned int* value);
int sys_parse_number_u8_arg(const char* s, unsigned char* value);

#endif
