#include "app_common.h"
#include "app_decimal.h"
/* Decimal conversion by bounded subtraction avoids a long-division runtime.
 * Field formatting shares this table instead of linking another copy. */
const unsigned long app_decimal_divisors[9]={1000000000UL,100000000UL,10000000UL,
    1000000UL,100000UL,10000UL,1000UL,100UL,10UL};
void app_print_dec32(unsigned long value) {
    unsigned char i,digit,started=0;
    for(i=0;i<9;++i) {
        digit=0;
        while(value>=app_decimal_divisors[i]) {value-=app_decimal_divisors[i];++digit;}
        if(digit || started) {
            app_putc((char)('0'+digit));started=1;
        }
    }
    app_putc((char)('0'+(unsigned char)value));
}
