#ifndef APP_DECIMAL_H
#define APP_DECIMAL_H
/* Unsigned 32-bit decimal, no newline. Field support is a separate link unit:
 * plain consumers need not pay for padding. Resident ABI remains dec16-only. */
void app_print_dec32(unsigned long value);
void app_print_dec32_field(unsigned long value,unsigned char width);
#endif
