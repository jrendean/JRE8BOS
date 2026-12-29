#include "basic_io.h"
#include "basic_runtime.h"
#include "basic_channels.h"
#include <string.h>
#include "basic_string.h"
#include "app_platform_i2c.h"
#include "rtc_mcp7940n.h"

/* The source and clock services share an overlay cache slot. The caller
 * resumes before any part of the expression executes. */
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
/* Plain data reaches the clock slot after PRINT unwinds. All transfers
 * bounce through fixed RAM. Failure discards the unpublished draft. */
static void append(register basic* b,register basic_output* out,const char* bytes,unsigned int n) {
    if(n>BASIC_OUTPUT_CAPACITY-out->used) b->error=BASIC_FULL;
    else if(!basic_store_write(b,out->store,BASIC_OUTPUT_BASE+out->used,bytes,n)) b->error=BASIC_IO;
    else out->used+=n;
}
static void output_item(register basic* b,register basic_output* out) {
    basic_string_mail* m=&basic_string_message;
    char* p=m->value;
    unsigned int n=m->length;
    if(m->start) {
        if(*p!='-') { memmove(p+1,p,n); *p=' '; ++n; }
        p[n++]=' ';
    }
    if(n) append(b,out,p,n);
    if(!b->error) {
        out->column=(unsigned char)((out->column+n)%14);
        if(m->target.selector=='\n') {
            append(b,out,"\r\n",2); out->column=0;
        } else if(m->target.selector==',') {
            n=14-out->column; memset(p,' ',n); append(b,out,p,n); out->column=0;
        }
    }
    if(!m->count) out->printing=0;
    m->mid=BASIC_STRING_DISPLAY_READY;
    b->request=BASIC_REQUEST_PRINT;
}
static void skip_space(basic* b) {
    const char* p=b->cursor+1;
    while(*p==' ' || *p=='\t') ++p;
    b->cursor=p;
}
static void service(basic* b) {
    basic_output* out=&((basic_runtime*)b)->output;
    if(b->request==BASIC_REQUEST_OUTPUT_START) {
        skip_space(b);
        if(!out->channel || *b->cursor!='0'+out->channel) { b->error=BASIC_IO; return; }
        skip_space(b);
        if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        skip_space(b); out->printing=1;
        basic_string_message.mid=0; b->request=BASIC_REQUEST_PRINT; return;
    }
    if(b->request==BASIC_REQUEST_OUTPUT_DATA) { output_item(b,out); return; }
    if(b->request==BASIC_REQUEST_SOURCE) basic_source_submit(b);
    else read_clock(b);
}
const basic_io_api app_overlay_api={{app_overlay_store},service};
