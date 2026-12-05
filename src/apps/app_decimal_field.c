#include "app_common.h"
#include "app_decimal.h"
extern const unsigned long app_decimal_divisors[9];
/* Count digits with the existing conversion thresholds, avoiding DIR's old
 * repeated 32-bit division. Kept separate so LABEL does not link field support. */
void app_print_dec32_field(unsigned long value,unsigned char width) {
    unsigned char i=0;
    while(i<9 && value<app_decimal_divisors[i]) ++i;
    i=10-i;
    while(width>i) {app_putc(' ');--width;}
    app_print_dec32(value);
}
