#include "jre8emu/rtc.h"
#include <string.h>
/* Independent behavioral model of Microchip MCP7940N DS20005010J.
 * Register/mode reference and limitations: docs/DEVICE_REFERENCES.md. */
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
    r->regs[7]=0x80; r->main_power=true; r->battery_power=true;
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
    r->regs[0]=(uint8_t)((r->regs[0]&0x80)|bcd(seconds)); r->regs[1]=bcd(minutes);
    r->regs[2]=twelve?(uint8_t)(0x40|(hour>=12?0x20:0)|bcd(hour%12?hour%12:12)):bcd(hour);
    r->regs[4]=bcd(day); r->regs[5]=(uint8_t)(bcd(month)|(year%4==0?0x20:0)); r->regs[6]=bcd(year);
    {
        unsigned alarm;
        for(alarm=0;alarm<2;++alarm) {
            unsigned base=alarm?0x11:0x0a, mask=(r->regs[base+3]>>4)&7;
            bool match=(r->regs[base]&0x7f)==(r->regs[0]&0x7f);
            if(mask>=1) match=match && r->regs[base+1]==r->regs[1];
            if(mask>=2) match=match && r->regs[base+2]==r->regs[2];
            if(mask==3 || mask==7) match=match && (r->regs[base+3]&7)==(r->regs[3]&7);
            if(mask>=4) match=match && r->regs[base+4]==r->regs[4];
            if(mask==7) match=match && r->regs[base+5]==(r->regs[5]&0x1f);
            if(mask==5 || mask==6) match=false; /* reserved modes never invent a match */
            if(match && (r->regs[7]&(0x10u<<alarm))) r->regs[base+3]|=8;
        }
    }
}
static bool running(const emu_rtc *r)
{
    return ((r->regs[0]&0x80) || (r->regs[7]&8)) &&
        (r->main_power || (r->battery_power && (r->regs[3]&8)));
}
void emu_rtc_advance(emu_rtc *r,emu_tick until)
{
    emu_tick elapsed;
    if(until<r->now) return;
    elapsed=until-r->now;
    r->now=until;
    if(!running(r)) { r->fraction=0; r->regs[3]&=0xdf; return; }
    r->regs[3]|=0x20;
    while(elapsed) {
        emu_tick chunk=elapsed>1000000000?1000000000:elapsed;
        emu_tick period=(r->regs[7]&4)?UINT64_C(7812500):UINT64_C(60000000000);
        int64_t adjustment=(int64_t)(2u*(r->regs[8]&127u))*1000000000/32768;
        uint64_t events;
        r->fraction+=(int64_t)chunk; elapsed-=chunk;
        r->trim_phase+=chunk; events=r->trim_phase/period; r->trim_phase%=period;
        if(!(r->regs[8]&128)) adjustment=-adjustment;
        r->fraction+=(int64_t)events*adjustment;
        while(r->fraction>=1000000000) { r->fraction-=1000000000; second(r); }
    }
}
static void timestamp(emu_rtc *r,unsigned base)
{
    r->regs[base]=r->regs[1]; r->regs[base+1]=r->regs[2];
    r->regs[base+2]=r->regs[4]; r->regs[base+3]=(uint8_t)((r->regs[5]&0x1f)|((r->regs[3]&7)<<5));
}
void emu_rtc_power(emu_rtc *r,bool main_power,bool battery_power)
{
    bool backup=battery_power && (r->regs[3]&8)!=0;
    if(!main_power && !backup) {
        emu_tick now=r->now;
        emu_rtc_init(r); r->now=now; r->regs[0]=0; r->regs[3]=1; r->regs[5]=1;
    } else if(r->main_power && !main_power && !(r->regs[3]&0x10)) {
        timestamp(r,0x18); r->regs[3]|=0x10;
    } else if(!r->main_power && main_power && (r->regs[3]&0x10)) timestamp(r,0x1c);
    r->main_power=main_power; r->battery_power=battery_power;
    if(!running(r)) r->regs[3]&=0xdf;
    emu_rtc_bus_reset(r);
}
bool emu_rtc_mfp(const emu_rtc *r)
{
    unsigned control=r->regs[7],enables=control&0x30;
    if(!r->main_power) return true; /* output disabled in backup domain */
    if(control&0x40) {
        static const unsigned hz[]={1,4096,8192,32768};
        unsigned frequency=(control&4)?64:hz[control&3];
        int64_t phase;
        if(!running(r)) return false;
        /* Corrected divider phase drives trimmed outputs. The direct 32768-Hz
         * setting bypasses trimming; neither phase advances while stopped. */
        phase=frequency==32768?(int64_t)(r->trim_phase%1000000000):r->fraction;
        if(phase<0) phase+=1000000000;
        return ((((uint64_t)phase*frequency*2)/1000000000)&1)!=0;
    }
    if(enables) {
        bool a=(r->regs[0x0d]&8)!=0,b=(r->regs[0x14]&8)!=0;
        bool polarity=(r->regs[0x0d]&0x80)!=0;
        bool active=enables==0x30?(polarity?(a||b):(a&&b)):(enables==0x10?a:b);
        return active?polarity:!polarity;
    }
    return (control&0x80)!=0;
}
static void write_register(emu_rtc *r)
{
    static const uint8_t masks[24]={0xff,0x7f,0x7f,0x0f,0x3f,0x1f,0xff,0xff,0xff,0,
        0x7f,0x7f,0x7f,0xff,0x3f,0x1f,0,0x7f,0x7f,0x7f,0xff,0x3f,0x1f,0};
    unsigned p=r->pointer;
    if(p>=0x20) r->regs[p]=r->byte;
    else if(p<24) {
        uint8_t value=(uint8_t)(r->byte&masks[p]);
        if(p==3) { value|=r->regs[3]&0x20; memset(r->regs+0x18,0,8); }
        if(p==5) value|=r->regs[5]&0x20;
        r->regs[p]=value;
        if(p==6) r->regs[5]=(uint8_t)((r->regs[5]&0x1f)|(binary(value)%4==0?0x20:0));
        if(p==0) { r->fraction=0; r->trim_phase=0; }
        if(running(r)) r->regs[3]|=0x20; else r->regs[3]&=0xdf;
    }
}
static bool received(emu_rtc *r)
{
    if(!r->addressed) {
        if(!r->main_power || (r->byte>>1)!=0x6f) return false;
        r->addressed=true; r->reading=(r->byte&1)!=0; r->expect_pointer=!r->reading;
        if(r->reading) memcpy(r->read_latch,r->regs,32);
        return true;
    }
    if(r->expect_pointer) {
        r->pointer=r->byte; r->expect_pointer=false; return r->pointer<96;
    }
    if(r->pointer>=96) return false;
    write_register(r);
    r->pointer=following(r->pointer); return true;
}
static void send_begin(emu_rtc *r)
{
    r->phase=SEND; r->bits=0;
    r->byte=r->pointer<32?r->read_latch[r->pointer]:r->pointer<96?r->regs[r->pointer]:0xff;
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
            if(r->pointer==0) memcpy(r->read_latch,r->regs,32);
            if(r->ack) send_begin(r); else { r->phase=IGNORE; r->drive_low=false; }
        }
    }
    r->scl=scl; r->sda=host_sda && !r->drive_low;
}
