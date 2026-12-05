#include "app_decimal.h"
#include "bdos.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static char output[64];static unsigned char used;
#ifdef DECIMAL_Z80_TEST
volatile unsigned int decimal_test_failure;
volatile unsigned char decimal_test_finished;
void decimal_test_stop(void){for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){decimal_test_failure=__LINE__;decimal_test_stop();}} while(0)
#endif
void bdos_console_putc(char c){assert(used<sizeof output-1);output[used++]=c;output[used]=0;}
static void check(unsigned long value,unsigned char width,const char* expected) {
    used=0;output[0]=0;
    if(width) app_print_dec32_field(value,width);else app_print_dec32(value);
    assert(!strcmp(output,expected));
}
static void run(void) {
    check(0,0,"0");check(0,6,"     0");check(1,6,"     1");
    check(9,0,"9");check(10,0,"10");check(99999UL,6," 99999");
    check(100000UL,6,"100000");check(1000000UL,6,"1000000");
    check(4294967295UL,0,"4294967295");check(4294967295UL,20,"          4294967295");
    check(2147483648UL,0,"2147483648");
}
#ifdef DECIMAL_Z80_TEST
void system_main(void){run();decimal_test_finished=1;decimal_test_stop();}
#else
int main(void){run();puts("PASS: decimal zero, padding, thresholds and full unsigned range");return 0;}
#endif
