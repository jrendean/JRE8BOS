#include "basic_io.h"
#include "basic_string.h"
#include "app_platform_i2c.h"
#include "rtc_mcp7940n.h"

/* An infrequent read-only service. There is no private cache bank for this
 * module. The caller resumes before any part of the expression executes. */
static void pair(char* p,unsigned char n) {
    p[0]='0'+n/10;
    p[1]='0'+n%10;
}
static void read_clock(basic* b) {
    i2c_bus_t bus;
    rtc_datetime_t now;
    basic_clock_mail* m=&basic_clock_message;
    app_platform_i2c_init(&bus);
    m->valid=(unsigned char)(rtc_mcp7940n_read(&bus,&now)==RTC_OK);
    if(m->valid) {
        pair(m->date,now.month); m->date[2]=m->date[5]='-';
        pair(m->date+3,now.day);
        pair(m->date+6,(unsigned char)(now.year/100));
        pair(m->date+8,(unsigned char)(now.year%100));
        pair(m->time,now.hour); m->time[2]=m->time[5]=':';
        pair(m->time+3,now.minute); pair(m->time+6,now.second);
    }
    b->request=b->clock_resume;
}
void basic_source_submit(basic*);
static void service(basic* b) {
    if(b->request==BASIC_REQUEST_SOURCE) basic_source_submit(b);
    else read_clock(b);
}
const basic_io_api app_overlay_api={{0},service};
