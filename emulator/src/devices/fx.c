/* R48 address/FX register transitions adapted from addr_data.v and vram_if.v,
 * jburks/vera-module 9e05b13, MIT (c) 2022 Frank van den Hoef; addr_data by
 * mooinglemur. Retained notice/provenance: third_party/vera-reference.
 * Registered next-state updates intentionally use the previous edge's values. */
#include "jre8emu/fx.h"
#include "jre8emu/state.h"
#include <string.h>

static int32_t signed_bits(uint32_t value,unsigned bits)
{ uint32_t sign=UINT32_C(1)<<(bits-1); return (int32_t)(value&(sign-1))-(int32_t)(value&sign); }
void emu_fx_init(emu_fx *f)
{ memset(f,0,sizeof *f); f->position[0]=f->position[1]=256; }
void emu_fx_reset(emu_fx *f)
{ uint32_t sum=f->accumulator; emu_fx_init(f); f->accumulator=sum; }
uint32_t emu_fx_output(const emu_fx *f)
{
    if(!(f->math&16)) return f->cache;
    int32_t product=signed_bits(f->cache&65535,16)*signed_bits(f->cache>>16,16);
    return f->accumulator+((f->math&32)?0u-(uint32_t)product:(uint32_t)product);
}
uint8_t emu_fx_cache_byte(const emu_fx *f) { return (uint8_t)(f->cache>>((f->index>>1)*8)); }
static int32_t increment(const emu_fx *f,unsigned port)
{
    unsigned index=f->flags[port]>>4;
    int32_t delta=index?index<=10?(int32_t)(1u<<(index-1)):(int32_t)(40u<<(index-11)):0;
    bool negative=(f->flags[port]&8)!=0;
    if(!index && (f->control&4) && (f->flags[port]&4)) delta=(f->flags[port]&2)?(negative?0:1):(negative?-1:0);
    else if(negative) delta=-delta;
    if(port && !negative && (f->control&8)) {
        bool first=(f->address[1]&3)==f->hop_start;
        if(index==3) delta=first?1:3;
        if(index==14) delta=first?1:319;
    }
    return delta;
}
static uint8_t increment_index(const emu_fx *f)
{
    unsigned byte=f->index>>1;
    byte=(f->math&1)?byte^1:(byte+1)&3;
    return (uint8_t)((byte<<1)|(f->index&1));
}
static unsigned fill_length(const emu_fx *f)
{ return ((f->position[1]>>9)-(f->position[0]>>9))&1023; }
uint8_t emu_fx_fill_high(const emu_fx *f) { return (uint8_t)((fill_length(f)>>3)<<1); }
uint8_t emu_fx_fill_low(const emu_fx *f)
{
    unsigned length=fill_length(f),x=f->position[0],y=f->position[1];
    bool four=(f->control&4)!=0,poly2=(f->control&7)==6 && (f->tile&1),valid=(length&768)!=768;
    unsigned out=poly2&&((x>>8)&1)?1:0;
    if(valid) out|=((length&7)<<1)|(!four?length&8?16:0:(x>>7)&16)|((x>>4)&96);
    if((!four && length>=16) || (four && !poly2 && length>=8) || (poly2 && (y&256))) out|=128;
    return (uint8_t)out;
}
void emu_fx_memory_output(const emu_fx *f,emu_fx_memory *out)
{
    bool cache=(f->ib_flags&EMU_FX_CACHEWRITE)!=0,four=(f->ib_flags&EMU_FX_FOURBIT)!=0;
    bool transparent=(f->ib_flags&EMU_FX_TRANSPARENT)!=0,cycle=(f->ib_flags&EMU_FX_CYCLE)!=0;
    uint8_t byte=cycle?emu_fx_cache_byte(f):f->ib_value,mask=0;
    uint32_t data=cache&&!cycle?emu_fx_output(f):(uint32_t)byte*UINT32_C(0x01010101);
    if(cache) {
        if(!transparent) mask=(uint8_t)~f->ib_value;
        else for(unsigned i=0;i<8;++i) {
            unsigned value=four?(data>>(i*4))&15:(data>>((i/2)*8))&255;
            if(value) mask|=(uint8_t)(1u<<i);
        }
    } else {
        unsigned select;
        if(four) {
            bool low=(f->ib_flags&EMU_FX_NIBBLE)!=0;
            select=(!transparent || (low?(byte&15):(byte>>4)))?(low?1:2):0;
        } else select=transparent&&!byte?0:3;
        mask=(uint8_t)(select<<((f->ib_address&3)*2));
    }
    out->word=f->ib_access?(uint16_t)(f->ib_address>>2):0; out->data=data; out->nibbles=mask;
    out->write=f->ib_access&&f->ib_write; out->access=f->ib_access;
}
void emu_fx_tick(emu_fx *f,const emu_fx_inputs *in)
{
    if(in->reset) { emu_fx_reset(f); return; }
    unsigned idle_mode=f->control&3;
    if(!in->read && !in->write && !f->fetch && !f->save && !f->ib_access && !f->ib_flags &&
       !f->reset_sum && !f->add_sum && f->save_port==f->fetch_port && !f->calc_tile &&
       !(f->calc_position && (idle_mode==2 || idle_mode==3)) && !(f->overflow && idle_mode==1)) return;
    emu_fx n=*f;
    unsigned reg=in->reg,mode=f->control&3,port=in->addrsel&1;
    bool data_access=(in->read||in->write) && (reg==3 || reg==4);
    bool four=(f->control&4)!=0,poly2=mode==2 && four && (f->tile&1);
    int32_t delta[2]={increment(f,0),increment(f,1)};
    bool nibble[2]={(f->flags[0]&2)!=0,(f->flags[1]&2)!=0};
    bool changed0=false,changed1=false;
    n.reset_sum=false; n.add_sum=false; n.ib_flags=0; n.ib_access=false; n.fetch=false;
    if(f->reset_sum) n.accumulator=0;
    else if(f->add_sum) n.accumulator=emu_fx_output(f);
    if(f->save) n.data[f->save_port?1:0]=in->vram;
    if(f->save && f->save_port && f->use_tile) { n.use_tile=false; n.calc_tile=true; }
    if(in->write && reg<=2) {
        uint32_t mask=reg==0?255:reg==1?65280:65536;
        unsigned shift=reg==0?0:reg==1?8:16;
        uint32_t value=reg==2?in->value&1:in->value;
        if(!reg && port && (f->control&8)) n.hop_start=in->value&3;
        if(!reg && port && poly2) { value=(f->address[1]&252)|(in->value&3); n.poke=true; }
        n.address[port]=(f->address[port]&~mask)|(value<<shift);
        if(reg==2) n.flags[port]=in->value&254;
    }
    if(in->write && reg<=2 && !port) changed0=true;
    else if(data_access && reg==3) {
        changed0=true; n.address[0]=(f->address[0]+(uint32_t)delta[0])&0x1ffff;
        if(four && (f->flags[0]&4) && !(f->flags[0]>>4)) n.flags[0]^=2;
    }
    if((in->read && reg==3 && mode==2) ||
       (data_access && reg==4 && (mode==1 || mode==3)) ||
       (in->read && reg==4 && mode==2 && !f->poke)) {
        for(unsigned i=0;i<2;++i) {
            int32_t step=f->times32[i]?(int32_t)(f->slope[i]<<5):signed_bits(f->slope[i],15);
            n.position[i]=(f->position[i]+(uint32_t)step)&0xfffff;
        }
    }
    if(data_access && reg==4 && mode==1) n.overflow=true;
    if((data_access && reg==4 && mode==3) || (in->read && reg==4 && mode==2 && !f->poke)) n.calc_position=true;
    if(in->read && (reg==3 || reg==4) && (f->control&32)) {
        unsigned read_port=reg-3,bit=(f->index>>1)*8;
        uint32_t value=f->data[read_port],mask=255;
        if(four) { value=(value>>((f->flags[read_port]&2)?0:4))&15; bit+=(f->index&1)?0:4; mask=15; }
        n.cache=(f->cache&~(mask<<bit))|(value<<bit);
    }
    if(in->write && reg==12 && in->dcsel==2) n.index=(in->value>>1)&7;
    else if(in->read && reg==3 && !(f->control&32) && mode==2 && (f->control&16)) n.index=increment_index(f);
    else if(in->read && (reg==3 || reg==4) && (f->control&32)) n.index=four?(f->index+1)&7:increment_index(f);
    if(data_access) n.ib_write=in->write;
    if(in->write && (reg==3 || reg==4)) {
        n.ib_address=f->address[reg-3]; n.ib_access=true;
        if(f->poke && mode==2 && reg==4) {
            unsigned bit=6-2*(in->value>>6),mask=3u<<bit;
            n.ib_value=(uint8_t)((f->data[1]&~mask)|(emu_fx_cache_byte(f)&mask)); n.poke=false;
        } else {
            n.ib_value=in->value;
            if(n.ib_address<0x1f9c0) {
                n.ib_flags=(uint8_t)((nibble[reg-3]?EMU_FX_NIBBLE:0)|(four?EMU_FX_FOURBIT:0)|
                    ((f->control&64)?EMU_FX_CACHEWRITE:0)|((f->control&128)?EMU_FX_TRANSPARENT:0)|
                    ((f->control&16)?EMU_FX_CYCLE:0));
            }
        }
    }
    if(in->write && reg>=9 && reg<=12) {
        unsigned r=reg-9;
        if(in->dcsel==2) {
            if(r==0) n.control=in->value;
            if(r==1) n.tile=in->value;
            if(r==2) n.map=in->value;
            if(r==3) { n.reset_sum=(in->value&128)!=0; n.add_sum=(in->value&64)!=0; n.math=in->value&49; }
        }
        if(in->dcsel==3) {
            unsigned axis=r/2;
            if(!(r&1)) n.slope[axis]=(f->slope[axis]&0x7f00)|in->value;
            else {
                n.slope[axis]=(uint16_t)((f->slope[axis]&255)|((in->value&127)<<8)); n.times32[axis]=(in->value&128)!=0;
                if(!axis && mode==1) n.position[0]&=~512u;
                if(mode==1 || mode==2) n.position[axis]=(n.position[axis]&~511u)|256;
            }
        }
        if(in->dcsel==4) {
            unsigned axis=r/2;
            if(!(r&1)) n.position[axis]=(n.position[axis]&~0x1fe00u)|((uint32_t)in->value<<9);
            else n.position[axis]=(n.position[axis]&0x1fffeu)|((uint32_t)(in->value&7)<<17)|(in->value>>7);
            n.calc_position=true;
        }
        if(in->dcsel==5 && r<2) n.position[r]=(n.position[r]&~510u)|((uint32_t)in->value<<1);
        if(in->dcsel==6) n.cache=(n.cache&~(UINT32_C(255)<<(r*8)))|((uint32_t)in->value<<(r*8));
    }
    if(in->read && in->dcsel==6) {
        if(reg==9) n.reset_sum=true;
        if(reg==10) n.add_sum=true;
    }
    /* Registered address priority. Position/tile calculations use old pixel
     * coordinates, just as the RTL combinational network before this edge. */
    if(in->write && reg<=2 && port) changed1=true;
    else if(f->calc_position && mode==3) {
        unsigned x=f->position[0]>>9,y=f->position[1]>>9,bits=1+2*(f->map&3),mask=(1u<<bits)-1;
        n.address[1]=(((unsigned)(f->map&252)<<9)+(((y>>3)&mask)<<bits)+((x>>3)&mask))&0x1ffff;
        n.flags[1]&=253; n.use_tile=true; n.calc_position=false; changed1=true;
    } else if(f->calc_tile) {
        unsigned x=f->position[0]>>9,y=f->position[1]>>9,limit=16u<<(2*(f->map&3));
        unsigned tile=(f->tile&2) && (x>=limit || y>=limit)?0:f->data[1];
        n.address[1]=(((unsigned)(f->tile&252)<<9)+(tile<<(four?5:6))+((y&7)<<(four?2:3))+((x&7)>>(four?1:0)))&0x1ffff;
        n.flags[1]=(uint8_t)((n.flags[1]&253)|((four&&(x&1))?2:0)); n.calc_tile=false; changed1=true;
    } else if((in->write && reg==4 && mode==2 && !f->poke) || (data_access && reg==4 && !mode) || (f->overflow && mode==1)) {
        int32_t step=delta[1];
        if(f->overflow && mode==1) { if(f->position[0]&512) { step+=delta[0]; n.position[0]&=~512u; } n.overflow=false; }
        n.address[1]=(f->address[1]+(uint32_t)step)&0x1ffff;
        if(four && (f->flags[1]&4) && !(f->flags[1]>>4)) n.flags[1]^=2;
        changed1=true;
    } else if(f->calc_position && mode==2) {
        int32_t x=signed_bits(f->position[0]>>(four?10:9),four?10:11);
        n.address[1]=(f->address[0]+(uint32_t)x)&0x1ffff;
        n.flags[1]=(uint8_t)((n.flags[1]&253)|((four&&(f->position[0]&512))?2:0));
        n.calc_position=false; changed1=true;
    }
    if(changed0 || changed1) { n.fetch=true; n.fetch_port=!changed0; }
    if(f->fetch) { n.ib_address=f->address[f->fetch_port?1:0]; n.ib_write=false; n.ib_access=true; }
    n.save=f->ib_access&&!f->ib_write; n.save_port=f->fetch_port;
    if(n.reset_sum) n.accumulator=0; /* DSP output-register reset is asynchronous. */
    *f=n;
}
bool emu_fx_valid(const emu_fx *f)
{
    return f->address[0]<0x20000 && f->address[1]<0x20000 && f->position[0]<0x100000 && f->position[1]<0x100000 &&
        f->ib_address<0x20000 && f->slope[0]<0x8000 && f->slope[1]<0x8000 && !(f->flags[0]&1) && !(f->flags[1]&1) &&
        !(f->math&~49) && f->index<8 && f->hop_start<4 && !(f->ib_flags&~31);
}
void emu_fx_state(emu_fx *f,emu_state_stream *s)
{
#define F(M,W) EMU_FIELD(emu_fx,M,W)
#define B(M) EMU_BOOL(emu_fx,M)
    static const emu_state_field fields[]={F(address,4),F(position,4),F(cache,4),F(accumulator,4),F(ib_address,4),F(slope,2),
        F(flags,1),F(data,1),F(control,1),F(tile,1),F(map,1),F(math,1),F(index,1),F(hop_start,1),B(times32),
        B(reset_sum),B(add_sum),B(poke),B(use_tile),B(calc_position),B(calc_tile),B(overflow),B(fetch),B(fetch_port),B(save),
        B(save_port),F(ib_flags,1),F(ib_value,1),B(ib_write),B(ib_access)};
#undef F
#undef B
    EMU_FIELDS(s,f,fields);
    if(s->reading && !emu_fx_valid(f)) s->failed=true;
}
