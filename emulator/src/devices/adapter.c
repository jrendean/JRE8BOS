/* Nominal digital PS/2 devices and SNES pads connected to actual firmware.
 * No host packets are injected into AVR SRAM. Pin assignments and framing
 * follow our maintained firmware/fixture; instructions run on the 8 MHz clock. */
#include "jre8emu/adapter.h"
#include "jre8emu/state.h"
#include <stdio.h>
#include <string.h>
static void pad_pins(emu_adapter *a)
{
    unsigned i;
    for(i=0;i<4;++i) emu_avr_drive(&a->avr,0,i+2,((a->latched[i]>>a->pad_bit)&1)==0);
}
static void changed(void *context,unsigned port,uint8_t before,uint8_t after)
{
    emu_adapter *a=context; unsigned rising=after&~before;
    if(port) return;
    if(rising&1) { memcpy(a->latched,a->pads,sizeof a->pads); a->pad_bit=0; }
    else if(rising&2) { if(a->pad_bit<16) ++a->pad_bit; }
    else return;
    pad_pins(a);
}
void emu_adapter_bind(emu_adapter *a) { a->avr.context=a; a->avr.pins_changed=changed; }
void emu_adapter_host(emu_adapter *a,bool latch,bool clock)
{
    if(!a->enabled) return;
    emu_avr_drive(&a->avr,1,0,latch); emu_avr_drive(&a->avr,1,1,clock);
}
emu_result emu_adapter_load(emu_adapter *a,const char *path,emu_tick now)
{
    uint8_t flash[8193]; FILE *file=fopen(path,"rb"); size_t count; bool failed;
    if(!file) return EMU_IO_ERROR;
    count=fread(flash,1,sizeof flash,file); failed=ferror(file)!=0;
    if(fclose(file) || failed) return EMU_IO_ERROR;
    if(!count || count>8192 || count%2 || now>UINT64_MAX-100000) return EMU_INVALID;
    memset(a,0,sizeof *a); emu_avr_init(&a->avr); memcpy(a->avr.flash,flash,count);
    a->enabled=true; a->now=now; a->next=now+125; emu_adapter_bind(a); return EMU_OK;
}
static void line(emu_adapter *a,unsigned port,bool clock,bool high)
{ emu_avr_drive(&a->avr,port?0:1,port?(clock?6:7):(clock?4:5),high); }
static unsigned pin(const emu_adapter *a,unsigned port,bool clock)
{ return (a->avr.data[port?0x39:0x36]>>(port?(clock?6:7):(clock?4:5)))&1; }
static void reply(emu_adapter *a,emu_ps2_device *p,uint8_t value)
{
    if(p->reply_count==8) { a->avr.fault=EMU_OVERFLOW; return; }
    p->reply[(p->reply_head+p->reply_count++)&7]=value;
}
static void response(emu_adapter *a,unsigned port)
{
    emu_ps2_device *p=&a->ps2[port]; uint8_t cmd=p->command;
    if(p->parity!=1 || (!p->parameter && cmd!=0xf2 && cmd!=0xf3 && cmd!=0xf4 &&
       cmd!=0xf5 && cmd!=0xf6 && cmd!=0xff)) { reply(a,p,0xfe); return; }
    reply(a,p,0xfa);
    if(p->parameter) {
        p->parameter=false; p->rates[0]=p->rates[1]; p->rates[1]=p->rates[2]; p->rates[2]=cmd;
        if(port && p->rates[0]==200 && p->rates[1]==100 && cmd==80) p->id=3;
    } else if(cmd==0xf3) p->parameter=true;
    else if(cmd==0xf2) { if(port) reply(a,p,p->id); else { reply(a,p,0xab); reply(a,p,0x83); } }
    else if(cmd==0xf4) p->stream=true;
    else if(cmd==0xf5 || cmd==0xf6) { p->stream=false; p->id=0; memset(p->rates,0,sizeof p->rates); }
    else if(cmd==0xff) { p->stream=false; p->id=0; reply(a,p,0xaa); if(port) reply(a,p,0); }
}
static void requests(emu_adapter *a,unsigned port)
{
    emu_ps2_device *p=&a->ps2[port]; unsigned ddr=a->avr.data[port?0x3a:0x37];
    unsigned clock=1u<<(port?6:4),data=clock<<1;
    if(ddr&clock) p->requested=true;
    if(!p->mode && p->requested && !(ddr&clock) && (ddr&data) && !pin(a,port,false)) {
        p->mode=2; p->requested=false; p->bit=p->phase=p->command=0; p->parity=0;
        p->next=a->now+20000;
    }
}
static void ps2_edge(emu_adapter *a,unsigned port)
{
    emu_ps2_device *p=&a->ps2[port]; emu_tick delay=20000;
    if(!p->mode) {
        if(p->reply_count) {
            p->byte=p->reply[p->reply_head]; p->reply_head=(p->reply_head+1)&7; --p->reply_count;
        } else if(p->count && p->stream) {
            p->byte=p->bytes[p->head]; p->head=(p->head+1)&255; --p->count;
        } else { p->next=0; return; }
        p->mode=1; p->bit=p->phase=0; p->parity=1;
        for(unsigned i=0;i<8;++i) p->parity^=(p->byte>>i)&1;
    }
    if(p->mode==1) {
        unsigned ddr=a->avr.data[port?0x3a:0x37];
        if(ddr&(1u<<(port?6:4))) { p->next=a->now+20000; return; }
        if(!p->phase) {
            unsigned value=p->bit==0?0:p->bit==9?p->parity:p->bit==10?1:(p->byte>>(p->bit-1))&1;
            line(a,port,false,value!=0); p->phase=1;
        } else if(p->phase==1) { line(a,port,true,false); p->phase=2; delay=40000; }
        else {
            line(a,port,true,true); p->phase=0;
            if(++p->bit==11) { p->mode=0; delay=100000; }
        }
    } else if(!p->phase) {
        if(p->bit==10) line(a,port,false,false);
        line(a,port,true,false); p->phase=1; delay=40000;
    } else {
        unsigned value=pin(a,port,false);
        if(p->bit<8) p->command|=(uint8_t)(value<<p->bit);
        if(p->bit<=8) p->parity^=(uint8_t)value;
        line(a,port,true,true); p->phase=0; delay=40000;
        if(++p->bit==11) {
            line(a,port,false,true); p->mode=0; response(a,port); delay=100000;
        }
    }
    if(a->now>UINT64_MAX-delay) { a->avr.fault=EMU_OVERFLOW; return; }
    p->next=a->now+delay;
}
emu_result emu_adapter_advance(emu_adapter *a,emu_tick until)
{
    if(!a->enabled) return EMU_OK;
    if(until<a->now) return EMU_BAD_TIME;
    if(until>UINT64_MAX-100000) return EMU_OVERFLOW;
    for(;;) {
        emu_tick next=a->next; unsigned port=2;
        for(unsigned i=0;i<2;++i) if(a->ps2[i].next && a->ps2[i].next<=next) { next=a->ps2[i].next; port=i; }
        if(next>until) break;
        a->now=next;
        if(port<2) ps2_edge(a,port);
        else {
            uint64_t before=a->avr.cycle;
            if(emu_avr_step(&a->avr)!=EMU_OK) return a->avr.fault;
            if(a->next>UINT64_MAX-(a->avr.cycle-before)*125) return EMU_OVERFLOW;
            a->next+=(a->avr.cycle-before)*125;
            for(unsigned i=0;i<2;++i) {
                requests(a,i);
                if(!a->ps2[i].next && (a->ps2[i].reply_count || (a->ps2[i].count && a->ps2[i].stream)))
                    a->ps2[i].next=a->now+20000;
            }
        }
        if(a->avr.fault!=EMU_OK) return a->avr.fault;
    }
    a->now=until; return EMU_OK;
}
static void byte(emu_ps2_device *p,uint8_t value)
{ p->bytes[(p->head+p->count++)&255]=value; }
emu_result emu_adapter_queue(emu_adapter *a,uint32_t event)
{
    unsigned type=event&255,device=(event>>8)&255,lo=(event>>16)&255,hi=event>>24;
    emu_ps2_device *p;
    if(!a->enabled) return EMU_INVALID;
    if(type==0x20 && device>=1 && device<=4) { a->pads[device-1]=(uint16_t)((lo|(hi<<8))&4095); return EMU_OK; }
    if(type==0x80) {
        p=&a->ps2[0]; if(p->count>253) return EMU_OVERFLOW;
        if(hi&2) byte(p,0xe0);
        if(!(hi&1)) byte(p,0xf0);
        byte(p,(uint8_t)lo);
    } else if(type==0x30 || type==0x31 || type==0x32 || type==0x82) {
        int x=type==0x30 || type==0x82?(int)(int8_t)lo:0,y=type==0x30 || type==0x82?(int)(int8_t)hi:0;
        p=&a->ps2[1]; if(!p->stream || p->count>252) return EMU_OVERFLOW;
        if(type==0x31) a->mouse_buttons=(uint8_t)(lo&7);
        if(type==0x82) a->mouse_buttons=(uint8_t)(device&7);
        byte(p,(uint8_t)(8|a->mouse_buttons|(x<0?16:0)|(y<0?32:0)));
        byte(p,(uint8_t)x); byte(p,(uint8_t)y);
        if(p->id==3) byte(p,type==0x32?(uint8_t)lo:0);
    } else return EMU_INVALID;
    return EMU_OK;
}
void emu_adapter_serialize(emu_adapter *a,emu_state_stream *s)
{
#define F(M,W) EMU_FIELD(emu_adapter,M,W)
    static const emu_state_field fields[]={F(next,8),F(now,8),F(pads,2),F(latched,2),F(pad_bit,4),F(mouse_buttons,1),EMU_BOOL(emu_adapter,enabled)};
#undef F
#define F(M,W) EMU_FIELD(emu_avr,M,W)
    static const emu_state_field core[]={F(flash,1),F(data,1),F(external,1),F(pc,2),F(cycle,8),F(irq_delay,1),F(fault,4)};
#undef F
#define F(M,W) EMU_FIELD(emu_ps2_device,M,W)
#define B(M) EMU_BOOL(emu_ps2_device,M)
    static const emu_state_field ps2[]={F(next,8),F(bytes,1),F(reply,1),F(rates,1),F(head,4),F(count,4),F(reply_head,4),F(reply_count,4),
        F(mode,1),F(phase,1),F(bit,1),F(byte,1),F(command,1),F(parity,1),F(id,1),B(requested),B(stream),B(parameter)};
#undef F
#undef B
    EMU_FIELDS(s,a,fields); EMU_FIELDS(s,&a->avr,core);
    for(unsigned i=0;i<2;++i) {
        emu_ps2_device *p=&a->ps2[i]; EMU_FIELDS(s,p,ps2);
        if(s->reading && (p->head>255 || p->count>256 || p->reply_head>7 || p->reply_count>8 ||
            p->mode>2 || p->phase>2 || p->bit>11 || (p->id!=0 && p->id!=3))) s->failed=true;
    }
    if(s->reading && (!a->enabled || a->pad_bit>16 || a->avr.pc>=4096 || a->avr.irq_delay>2 ||
        a->avr.fault>EMU_IO_ERROR || (a->avr.fault==EMU_OK && a->next<=a->now))) s->failed=true;
}
