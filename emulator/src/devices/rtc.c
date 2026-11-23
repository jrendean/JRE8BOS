#include "jre8emu/rtc.h"
#include <string.h>
enum { RECEIVE, SLAVE_ACK, SEND, MASTER_ACK, IGNORE };
static unsigned binary(uint8_t n) { return (n>>4)*10u+(n&15u); }
static uint8_t bcd(unsigned n) { return (uint8_t)(((n/10)<<4)|(n%10)); }
static uint8_t following(uint8_t n) { return n==0x1f?0:n==0x5f?0x20:(uint8_t)(n+1); }
void emu_rtc_bus_reset(emu_rtc *r)
{
    r->scl=true; r->sda=true; r->drive_low=false; r->phase=IGNORE;
    r->bits=0; r->ack_stage=0; r->addressed=false;
}
void emu_rtc_init(emu_rtc *r)
{
    memset(r,0,sizeof *r);
    /* Explicit deterministic initial calendar: 2000-01-01 00:00:00, running.
     * No host wall-clock reads, including in turbo/headless mode. */
    r->regs[0]=0x80; r->regs[3]=0x2f; r->regs[4]=1; r->regs[5]=0x21;
    emu_rtc_bus_reset(r);
}
static void second(emu_rtc *r)
{
    unsigned seconds=binary(r->regs[0]&0x7f)+1;
    unsigned minutes=binary(r->regs[1]&0x7f), hour=binary(r->regs[2]&0x3f);
    bool twelve=(r->regs[2]&0x40)!=0;
    unsigned day=binary(r->regs[4]&0x3f), month=binary(r->regs[5]&0x1f);
    unsigned year=binary(r->regs[6]);
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(twelve) { hour=binary(r->regs[2]&0x1f)%12+((r->regs[2]&0x20)?12:0); }
    if(seconds>=60) { seconds=0; ++minutes; }
    if(minutes>=60) { minutes=0; ++hour; }
    if(hour>=24) {
        unsigned limit=(month>=1 && month<=12)?days[month-1]:31;
        if(month==2 && year%4==0) ++limit;
        hour=0; ++day;
        r->regs[3]=(uint8_t)((r->regs[3]&0x38)|((r->regs[3]&7)%7+1));
        if(day>limit) { day=1; ++month; }
        if(month>12) { month=1; year=(year+1)%100; }
    }
    r->regs[0]=(uint8_t)(0x80|bcd(seconds)); r->regs[1]=bcd(minutes);
    r->regs[2]=twelve?(uint8_t)(0x40|(hour>=12?0x20:0)|bcd(hour%12?hour%12:12)):bcd(hour);
    r->regs[4]=bcd(day); r->regs[5]=(uint8_t)(bcd(month)|(year%4==0?0x20:0)); r->regs[6]=bcd(year);
}
void emu_rtc_advance(emu_rtc *r,emu_tick until)
{
    emu_tick elapsed=until-r->now;
    r->now=until;
    if(!(r->regs[0]&0x80)) { r->fraction=0; return; }
    r->fraction+=elapsed;
    while(r->fraction>=1000000000) { r->fraction-=1000000000; second(r); }
}
static bool received(emu_rtc *r)
{
    if(!r->addressed) {
        if((r->byte>>1)!=0x6f) return false;
        r->addressed=true; r->reading=(r->byte&1)!=0; r->expect_pointer=!r->reading;
        return true;
    }
    if(r->expect_pointer) {
        r->pointer=r->byte; r->expect_pointer=false; return r->pointer<96;
    }
    if(r->pointer>=96) return false;
    if(r->pointer==3) r->regs[3]=(uint8_t)((r->regs[3]&0x20)|(r->byte&0x1f));
    else if(r->pointer==5) r->regs[5]=(uint8_t)((r->regs[5]&0x20)|(r->byte&0x1f));
    else r->regs[r->pointer]=r->byte;
    if(r->pointer==0) {
        r->fraction=0;
        r->regs[3]=(uint8_t)((r->regs[3]&~0x20u)|((r->byte&0x80)?0x20u:0u));
    }
    r->pointer=following(r->pointer); return true;
}
static void send_begin(emu_rtc *r)
{
    r->phase=SEND; r->bits=0;
    r->byte=r->pointer<96?r->regs[r->pointer]:0xff;
    r->drive_low=(r->byte&0x80)==0;
}
void emu_rtc_lines(emu_rtc *r,bool scl,bool host_sda)
{
    bool sda=host_sda && !r->drive_low;
    bool rising=!r->scl && scl, falling=r->scl && !scl;
    if(r->scl && scl && r->sda && !sda) {
        r->phase=RECEIVE; r->byte=0; r->bits=0; r->addressed=false; r->drive_low=false;
    } else if(r->scl && scl && !r->sda && sda) {
        r->phase=IGNORE; r->drive_low=false;
    } else if(rising) {
        if(r->phase==RECEIVE) {
            r->byte=(uint8_t)((r->byte<<1)|(sda?1u:0u));
            if(++r->bits==8) { r->ack=received(r); r->phase=SLAVE_ACK; r->ack_stage=0; }
        } else if(r->phase==SLAVE_ACK && r->ack_stage==1) r->ack_stage=2;
        else if(r->phase==SEND) ++r->bits;
        else if(r->phase==MASTER_ACK) { r->ack=!sda; r->bits=1; }
    } else if(falling) {
        if(r->phase==SLAVE_ACK) {
            if(!r->ack_stage) { r->drive_low=r->ack; r->ack_stage=1; }
            else if(r->ack_stage==2) {
                r->drive_low=false;
                if(!r->ack) r->phase=IGNORE;
                else if(r->reading) send_begin(r);
                else { r->phase=RECEIVE; r->bits=0; r->byte=0; }
            }
        } else if(r->phase==SEND) {
            if(r->bits==8) { r->drive_low=false; r->phase=MASTER_ACK; r->bits=0; }
            else r->drive_low=((r->byte>>(7-r->bits))&1)==0;
        } else if(r->phase==MASTER_ACK && r->bits) {
            r->pointer=following(r->pointer);
            if(r->ack) send_begin(r); else { r->phase=IGNORE; r->drive_low=false; }
        }
    }
    r->scl=scl; r->sda=host_sda && !r->drive_low;
}
