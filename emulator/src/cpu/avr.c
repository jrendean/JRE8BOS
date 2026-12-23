/* Independent ATtiny861A executor, Microchip DS40002198B (2021), AVRe;
 * GPIO/PCINT register map: Atmel 8197C (2011). No external CPU code imported.
 * Unsupported peripherals/opcodes stop explicitly. See docs/ADAPTER_FIRMWARE.md. */
#include "jre8emu/avr.h"
#include <string.h>
enum {C=1,Z=2,N=4,V=8,S=16,H=32,T=64,I=128,SREG=0x5f};
static unsigned word(const uint8_t *p) { return p[0]|((unsigned)p[1]<<8); }
static void pair(uint8_t *p,unsigned value) { p[0]=(uint8_t)value; p[1]=(uint8_t)(value>>8); }
static bool supported_address(unsigned address)
{
    return address<0x20 || address>=0x60 || (address>=0x36 && address<=0x3b) ||
        address==0x42 || address==0x43 || address==0x48 || address==0x5a || address==0x5b ||
        (address>=0x5d && address<=0x5f);
}
static void pins(emu_avr *a,unsigned port)
{
    unsigned pin=port?0x36:0x39,ddr=pin+1,out=pin+2;
    uint8_t before=a->data[pin],after=(uint8_t)((a->external[port]&~a->data[ddr])|(a->data[out]&a->data[ddr]));
    uint8_t change=(uint8_t)((before^after)&a->data[port?0x42:0x43]);
    a->data[pin]=after;
    if(change) a->data[0x5a]|=32;
    if(before!=after && a->pins_changed) a->pins_changed(a->context,port,before,after);
}
void emu_avr_drive(emu_avr *a,unsigned port,unsigned bit,bool high)
{
    if(port>1 || bit>7) { a->fault=EMU_INVALID; return; }
    a->external[port]=(uint8_t)((a->external[port]&~(1u<<bit))|(high?1u<<bit:0)); pins(a,port);
}
void emu_avr_init(emu_avr *a)
{
    memset(a,0,sizeof *a); memset(a->flash,0xff,sizeof a->flash);
    a->external[0]=a->external[1]=255; a->data[0x36]=a->data[0x39]=255;
    pair(a->data+0x5d,0x25f);
}
uint8_t emu_avr_read(emu_avr *a,unsigned address)
{
    if(address>=sizeof a->data) { a->fault=EMU_UNMAPPED; return 0; }
    if(!supported_address(address)) { a->fault=EMU_UNIMPLEMENTED; return 0; }
    return a->data[address];
}
void emu_avr_write(emu_avr *a,unsigned address,uint8_t value)
{
    if(address>=sizeof a->data) { a->fault=EMU_UNMAPPED; return; }
    if(!supported_address(address) || (address==0x48 && value!=0 && value!=128)) {
        a->fault=EMU_UNIMPLEMENTED; return;
    }
    if(address==0x5a) a->data[address]&=(uint8_t)~value; /* GIFR write-one clear. */
    else if(address==0x36 || address==0x39) a->data[address+2]^=value; /* PIN toggles PORT. */
    else a->data[address]=value;
    if(address>=0x36 && address<=0x3b) pins(a,address<0x39?1:0);
}
static void push(emu_avr *a,uint8_t value)
{
    unsigned sp=word(a->data+0x5d);
    if(sp<0x60 || sp>=sizeof a->data) { a->fault=EMU_INVALID; return; }
    a->data[sp]=value; pair(a->data+0x5d,sp-1);
}
static uint8_t pop(emu_avr *a)
{
    unsigned sp=word(a->data+0x5d)+1;
    if(sp<0x60 || sp>=sizeof a->data) { a->fault=EMU_INVALID; return 0; }
    pair(a->data+0x5d,sp); return a->data[sp];
}
static void call(emu_avr *a,unsigned pc) { push(a,(uint8_t)pc); push(a,(uint8_t)(pc>>8)); }
static unsigned arithmetic(emu_avr *a,unsigned x,unsigned y,unsigned carry,bool sub,bool chained)
{
    unsigned r=(sub?x-y-carry:x+y+carry)&255;
    bool c=sub?x<y+carry:x+y+carry>255;
    bool h=sub?(x&15)<(y&15)+carry:(x&15)+(y&15)+carry>15;
    bool v=((sub?(x^y):~(x^y))&(x^r)&128)!=0,n=(r&128)!=0;
    a->data[SREG]=(uint8_t)((a->data[SREG]&(I|T))|(c?C:0)|(h?H:0)|(v?V:0)|
        (n?N:0)|(n!=v?S:0)|(!r && (!chained || (a->data[SREG]&Z))?Z:0));
    return r;
}
static void logical(emu_avr *a,unsigned r)
{ a->data[SREG]=(uint8_t)((a->data[SREG]&(I|T|H|C))|(!r?Z:0)|(r&128?N|S:0)); }
static unsigned skip(emu_avr *a)
{
    unsigned op=word(a->flash+a->pc*2),n=((op&0xfe0e)==0x940c || (op&0xfe0e)==0x940e ||
        (op&0xfc0f)==0x9000)?2:1;
    a->pc=(uint16_t)((a->pc+n)&4095); return n;
}
emu_result emu_avr_step(emu_avr *a)
{
    unsigned op,d,r,x,y,k,result,clocks=1,pc=a->pc;
    uint8_t *reg=a->data;
    if(a->fault!=EMU_OK) return a->fault;
    if(a->cycle>UINT64_MAX-4) return a->fault=EMU_OVERFLOW;
    if(pc>=4096) return a->fault=EMU_INVALID;
    if((reg[SREG]&I) && !a->irq_delay && (reg[0x5a]&32) && (reg[0x5b]&48)) {
        call(a,pc); reg[SREG]&=(uint8_t)~I; reg[0x5a]&=(uint8_t)~32; a->pc=2; a->cycle+=4;
        return a->fault;
    }
    op=word(a->flash+pc*2); a->pc=(uint16_t)((pc+1)&4095);
    d=(op>>4)&31; r=(op&15)|((op>>5)&16); x=reg[d]; y=reg[r];
    k=(op&15)|((op>>4)&240);
    if(!op) { /* NOP */ }
    else if((op&0xf000)==0xe000) reg[16+((op>>4)&15)]=(uint8_t)k;
    else if((op&0xf000)==0xc000 || (op&0xf000)==0xd000) {
        int displacement=(int)(op&4095); if(displacement&2048) displacement-=4096;
        if(op&0x1000) { call(a,a->pc); clocks=3; } else clocks=2;
        a->pc=(uint16_t)((a->pc+displacement)&4095);
    } else if((op&0xf800)==0xb000 || (op&0xf800)==0xb800) {
        unsigned address=0x20+(op&15)+((op>>5)&48);
        if(op&0x800) emu_avr_write(a,address,(uint8_t)x); else reg[d]=emu_avr_read(a,address);
    } else if((op&0xfc00)>=0x0400 && (op&0xfc00)<=0x2c00) {
        unsigned group=op&0xfc00;
        switch(group) {
        case 0x0400: (void)arithmetic(a,x,y,reg[SREG]&C,true,true); break; /* CPC */
        case 0x0800: reg[d]=(uint8_t)arithmetic(a,x,y,reg[SREG]&C,true,true); break;
        case 0x0c00: reg[d]=(uint8_t)arithmetic(a,x,y,0,false,false); break;
        case 0x1000: if(x==y) clocks+=skip(a); break;
        case 0x1400: (void)arithmetic(a,x,y,0,true,false); break;
        case 0x1800: reg[d]=(uint8_t)arithmetic(a,x,y,0,true,false); break;
        case 0x1c00: reg[d]=(uint8_t)arithmetic(a,x,y,reg[SREG]&C,false,false); break;
        case 0x2000: reg[d]=(uint8_t)(x&y); logical(a,reg[d]); break;
        case 0x2400: reg[d]=(uint8_t)(x^y); logical(a,reg[d]); break;
        case 0x2800: reg[d]=(uint8_t)(x|y); logical(a,reg[d]); break;
        case 0x2c00: reg[d]=(uint8_t)y; break;
        default: a->fault=EMU_UNIMPLEMENTED; break;
        }
    } else if((op&0xf000)>=0x3000 && (op&0xf000)<=0x7000) {
        d=16+((op>>4)&15); x=reg[d];
        switch(op&0xf000) {
        case 0x3000: (void)arithmetic(a,x,k,0,true,false); break;
        case 0x4000: reg[d]=(uint8_t)arithmetic(a,x,k,reg[SREG]&C,true,true); break;
        case 0x5000: reg[d]=(uint8_t)arithmetic(a,x,k,0,true,false); break;
        case 0x6000: reg[d]=(uint8_t)(x|k); logical(a,reg[d]); break;
        case 0x7000: reg[d]=(uint8_t)(x&k); logical(a,reg[d]); break;
        }
    } else if((op&0xff00)==0x0100) {
        d=((op>>4)&15)*2; r=(op&15)*2; reg[d]=reg[r]; reg[d+1]=reg[r+1];
    } else if((op&0xd000)==0x8000) {
        unsigned pointer=(op&8)?28:30,offset=(op&7)|((op>>7)&24)|((op>>8)&32);
        unsigned address=word(reg+pointer)+offset;
        if(op&0x200) emu_avr_write(a,address,(uint8_t)x); else reg[d]=emu_avr_read(a,address);
        clocks=2;
    } else if((op&0xfc0f)==0x9000) {
        unsigned address=word(a->flash+a->pc*2); a->pc=(uint16_t)((a->pc+1)&4095);
        if(op&0x200) emu_avr_write(a,address,(uint8_t)x); else reg[d]=emu_avr_read(a,address);
        clocks=2;
    } else if((op&0xfc00)==0x9000 && (op&15)!=15) {
        unsigned mode=op&15;
        if(mode==4 || mode==5) {
            unsigned z=word(reg+30); reg[d]=a->flash[z&8191]; if(mode==5) pair(reg+30,z+1); clocks=3;
        } else if(mode==1 || mode==2 || mode==9 || mode==10 || mode==12 || mode==13 || mode==14) {
            unsigned pointer=mode>=12?26:mode>=8?28:30,address=word(reg+pointer);
            if(mode==2 || mode==10 || mode==14) --address;
            if(op&0x200) emu_avr_write(a,address,(uint8_t)x); else reg[d]=emu_avr_read(a,address);
            if(mode==1 || mode==9 || mode==13) pair(reg+pointer,address+1);
            if(mode==2 || mode==10 || mode==14) pair(reg+pointer,address);
            clocks=2;
        } else a->fault=EMU_UNIMPLEMENTED;
    } else if((op&0xfe0f)==0x920f) { push(a,(uint8_t)x); clocks=2; }
    else if((op&0xfe0f)==0x900f) { reg[d]=pop(a); clocks=2; }
    else if((op&0xff00)==0x9600 || (op&0xff00)==0x9700) {
        bool sub=(op&0x100)!=0,n,v,c;
        d=24+((op>>4)&3)*2; k=(op&15)|((op>>2)&48); x=word(reg+d);
        result=(sub?x-k:x+k)&65535; n=(result&32768)!=0;
        v=sub?(x&32768) && !n:!(x&32768) && n;
        c=sub?x<k:x+k>65535; pair(reg+d,result);
        reg[SREG]=(uint8_t)((reg[SREG]&(I|T|H))|(n?N:0)|(v?V:0)|(n!=v?S:0)|(!result?Z:0)|(c?C:0)); clocks=2;
    } else if((op&0xfc00)==0xf000 || (op&0xfc00)==0xf400) {
        bool set=(reg[SREG]&(1u<<(op&7)))!=0;
        if(set!=((op&0x400)!=0)) {
            int offset=(int)((op>>3)&127); if(offset&64) offset-=128;
            a->pc=(uint16_t)((a->pc+offset)&4095); clocks=2;
        }
    } else if((op&0xfc08)==0xfc00) {
        bool set=(reg[d]&(1u<<(op&7)))!=0;
        if(set==((op&0x200)!=0)) clocks+=skip(a);
    } else if((op&0xfe08)==0xfa00) {
        reg[SREG]=(uint8_t)((reg[SREG]&~T)|((x&(1u<<(op&7)))?T:0));
    } else if((op&0xfe08)==0xf800) {
        reg[d]=(uint8_t)((x&~(1u<<(op&7)))|((reg[SREG]&T)?1u<<(op&7):0));
    } else if((op&0xff00)>=0x9800 && (op&0xff00)<=0x9b00) {
        unsigned address=0x20+((op>>3)&31),mask=1u<<(op&7); x=emu_avr_read(a,address);
        if((op&0xff00)==0x9800 || (op&0xff00)==0x9a00) {
            emu_avr_write(a,address,(uint8_t)(op&0x200?x|mask:x&~mask)); clocks=2;
        } else if(((x&mask)!=0)==((op&0x200)!=0)) clocks+=skip(a);
    } else if((op&0xff8f)==0x9408) {
        unsigned mask=1u<<((op>>4)&7); reg[SREG]|=(uint8_t)mask;
        if(mask==I) a->irq_delay=2;
    } else if((op&0xff8f)==0x9488) reg[SREG]&=(uint8_t)~(1u<<((op>>4)&7));
    else if(op==0x9508 || op==0x9518) {
        unsigned high=pop(a); a->pc=(uint16_t)(((high<<8)|pop(a))&4095); clocks=4;
        if(op==0x9518) { reg[SREG]|=I; a->irq_delay=2; }
    } else if(op==0x9409 || op==0x9509) {
        if(op==0x9509) { call(a,a->pc); clocks=3; } else clocks=2;
        a->pc=(uint16_t)(word(reg+30)&4095);
    } else if(op==0x95c8) { reg[0]=a->flash[word(reg+30)&8191]; clocks=3; }
    else if((op&0xfe00)==0x9400) {
        unsigned mode=op&15;
        if(mode==0) { reg[d]=(uint8_t)~x; logical(a,reg[d]); reg[SREG]|=C; }
        else if(mode==1) reg[d]=(uint8_t)arithmetic(a,0,x,0,true,false);
        else if(mode==2) reg[d]=(uint8_t)((x<<4)|(x>>4));
        else if(mode==3 || mode==10) {
            bool v,n;
            result=(mode==3?x+1:x-1)&255; v=x==(mode==3?127u:128u); n=(result&128)!=0;
            reg[d]=(uint8_t)result;
            reg[SREG]=(uint8_t)((reg[SREG]&(I|T|H|C))|(n?N:0)|(v?V:0)|(n!=v?S:0)|(!result?Z:0));
        } else if(mode==5 || mode==6 || mode==7) {
            bool n,c=(x&1)!=0,v;
            result=(x>>1)|(mode==5?(x&128u):mode==7?((unsigned)(reg[SREG]&C)<<7):0u);
            n=(result&128)!=0; v=n!=c; reg[d]=(uint8_t)result;
            reg[SREG]=(uint8_t)((reg[SREG]&(I|T|H))|(n?N:0)|(v?V:0)|(n!=v?S:0)|(!result?Z:0)|(c?C:0));
        } else a->fault=EMU_UNIMPLEMENTED;
    } else a->fault=EMU_UNIMPLEMENTED;
    if(a->fault!=EMU_OK) a->pc=(uint16_t)pc;
    else { a->cycle+=clocks; if(a->irq_delay) --a->irq_delay; }
    return a->fault;
}
