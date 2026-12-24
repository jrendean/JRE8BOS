/* Exercise DATE's actual parsers; RTC setters remain the authoritative device
 * validators. No I2C hardware or native filesystem is involved here. */
#include <assert.h>
#include <stdio.h>
#include "../../src/apps/os/date.c"
#ifdef DATE_PARSE_Z80_TEST
volatile unsigned int date_parse_failure;
volatile unsigned char date_parse_finished;
void date_parse_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { date_parse_failure=__LINE__;date_parse_stop(); } } while(0)
#endif
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* s) { (void)s; }
void bdos_exit(unsigned char code) { (void)code; }
void bdos_exit_success(void) {}
void app_platform_i2c_init(i2c_bus_t* bus) { (void)bus; }
rtc_status_t rtc_mcp7940n_probe(i2c_bus_t* bus) { (void)bus;return RTC_ERR_NOT_FOUND; }
rtc_status_t rtc_mcp7940n_read(i2c_bus_t* bus,rtc_datetime_t* value) {
    (void)bus;(void)value;return RTC_ERR_NOT_FOUND;
}
rtc_status_t rtc_mcp7940n_read_status(i2c_bus_t* bus,rtc_mcp7940n_status_t* value) {
    (void)bus;(void)value;return RTC_ERR_NOT_FOUND;
}
rtc_status_t rtc_mcp7940n_set_date(i2c_bus_t* bus,unsigned int y,unsigned char m,unsigned char d) {
    (void)bus;(void)y;(void)m;(void)d;return RTC_ERR_NOT_FOUND;
}
rtc_status_t rtc_mcp7940n_set_time(i2c_bus_t* bus,unsigned char h,unsigned char m,unsigned char s) {
    (void)bus;(void)h;(void)m;(void)s;return RTC_ERR_NOT_FOUND;
}
rtc_status_t rtc_mcp7940n_set_square_wave(i2c_bus_t* bus,unsigned int hz) {
    (void)bus;(void)hz;return RTC_ERR_NOT_FOUND;
}
static void run(void) {
    unsigned int year,hz;unsigned char month,day,h,m,s;
    assert(parse_date("02-29-2000",&year,&month,&day) && year==2000 && month==2 && day==29);
    assert(!parse_date("02-29-2001",&year,&month,&day));
    assert(!parse_date("12/31-2099",&year,&month,&day));
    assert(!parse_date("12-31-2100",&year,&month,&day));
    assert(parse_time("23:59:59",&h,&m,&s) && h==23 && m==59 && s==59);
    assert(!parse_time("24:00",&h,&m,&s));
    assert(parse_sqw("32768",&hz) && hz==32768U);
    assert(parse_sqw("OFF",&hz) && !hz);
    assert(!parse_sqw("98304",&hz)); /* Would wrap to 32768 on both targets. */
    assert(!parse_sqw("65537",&hz)); /* Would wrap to the valid frequency 1. */
    assert(!parse_sqw("327680",&hz));
}
#ifdef DATE_PARSE_Z80_TEST
void system_main(void) { run();date_parse_finished=1;date_parse_stop(); }
#else
int main(void) { run();puts("PASS: DATE calendar, time and square-wave decimal boundaries");return 0; }
#endif
