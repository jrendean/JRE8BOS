#include "jre8emu/gpio.h"
#include <string.h>
static uint8_t c_mask(const emu_ppi *p)
{
    return (uint8_t)(((p->control&8)?0xf0:0)|((p->control&1)?15:0));
}
static uint8_t b_pins(const emu_ppi *p) { return (p->control&2)?0xff:p->latch[1]; }
static uint8_t lcd_pins(const emu_ppi *p) { return p->latch[2]&(uint8_t)~c_mask(p); }
/* HD44780U ADE-207-272(Z), Rev 0.0, instruction tables and RAM addressing.
 * Behavioral reference only; see docs/DEVICE_REFERENCES.md. No ROM/font import. */
static void lcd_step(emu_gpio *g,bool increment)
{
    unsigned a=g->lcd_address;
    if(g->lcd_cgram_mode) a=(a+(increment?1u:63u))&63u;
    else if(g->lcd_function&8) {
        if(increment) a=a==0x27?0x40:a==0x67?0:a+1;
        else a=a==0?0x67:a==0x40?0x27:a-1;
    } else a=increment?(a==0x4f?0:a+1):(a==0?0x4f:a-1);
    g->lcd_address=(uint8_t)(a&127u);
}
static void lcd_shift(emu_gpio *g,bool right)
{
    unsigned width=(g->lcd_function&8)?40u:80u;
    g->lcd_shift=(uint8_t)((g->lcd_shift+(right?width-1:1))%width);
}
void emu_gpio_reset(emu_gpio *g)
{
    unsigned i;
    for(i=0;i<2;++i) { memset(&g->ppi[i],0,sizeof g->ppi[i]); g->ppi[i].control=0x9b; }
    g->latch=true; g->clock=true; g->active=false;
    emu_adapter_host(&g->adapter,true,true);
    emu_rtc_bus_reset(&g->rtc);
}
void emu_gpio_init(emu_gpio *g)
{
    memset(g,0,sizeof *g); memset(g->lcd_ddram,' ',sizeof g->lcd_ddram);
    g->lcd_control=2;
    emu_rtc_init(&g->rtc); emu_gpio_reset(g);
}
emu_result emu_gpio_advance(emu_gpio *g,emu_tick until)
{
    emu_result result=emu_adapter_advance(&g->adapter,until);
    if(result!=EMU_OK) return result;
    g->now=until; emu_rtc_advance(&g->rtc,until); return EMU_OK;
}
emu_result emu_gpio_queue_input(emu_gpio *g,uint32_t packet)
{
    if(g->adapter.enabled) return EMU_UNIMPLEMENTED;
    if(g->input_count==15) return EMU_OVERFLOW; /* 16-slot firmware ring reserves one slot. */
    g->input[(g->input_head+g->input_count)&15]=packet; ++g->input_count; return EMU_OK;
}
static void lcd_byte(emu_gpio *g,uint8_t byte,bool rs)
{
    if(g->now<g->lcd_busy) return;
    g->lcd_busy=g->now+37000;
    if(rs) {
        if(g->lcd_cgram_mode) g->lcd_cgram[g->lcd_address&63]=byte&31;
        else g->lcd_ddram[g->lcd_address&127]=byte;
        lcd_step(g,(g->lcd_control&2)!=0);
        if(!g->lcd_cgram_mode && (g->lcd_control&1)) lcd_shift(g,(g->lcd_control&2)==0);
    } else if(byte&0x80) { g->lcd_address=byte&127; g->lcd_cgram_mode=false; }
    else if(byte&0x40) { g->lcd_address=byte&63; g->lcd_cgram_mode=true; }
    else if(byte&0x20) { g->lcd_four_bit=(byte&0x10)==0; g->lcd_function=byte&0x1c; }
    else if(byte&0x10) {
        if(byte&8) lcd_shift(g,(byte&4)!=0);
        else lcd_step(g,(byte&4)!=0);
    } else if(byte&8) g->lcd_display=byte&7;
    else if(byte&4) g->lcd_control=byte&3;
    else if(byte&3) {
        g->lcd_address=0; g->lcd_shift=0; g->lcd_cgram_mode=false; g->lcd_busy=g->now+1520000;
        if(!(byte&2)) { memset(g->lcd_ddram,' ',sizeof g->lcd_ddram); g->lcd_control|=2; }
    }
}
static void wires(emu_gpio *g,uint8_t old_c)
{
    emu_ppi *p=&g->ppi[0];
    uint8_t b=b_pins(p), c=lcd_pins(p);
    bool latch=(b&0x10)!=0, clock=(b&0x20)!=0;
    emu_adapter_host(&g->adapter,latch,clock);
    emu_rtc_lines(&g->rtc,(b&1)!=0,(b&2)!=0);
    if(latch && !g->latch) {
        g->shift=0; g->bit=0; g->active=true;
        if(g->input_count) { g->shift=g->input[g->input_head]; g->input_head=(g->input_head+1)&15; --g->input_count; }
    }
    if(!latch) g->active=false;
    else if(clock && !g->clock && g->active) { if(++g->bit>=32) g->active=false; }
    g->latch=latch; g->clock=clock;
    if((c&0x80) && !(old_c&0x80) && (c&0x40)) {
        /* Latch once per byte so a rollover/deadline between nibbles cannot
         * produce a torn status/data value. Debugger peeks never clock this. */
        if(!g->lcd_read_half) g->lcd_read=(c&0x20)?
            (g->lcd_cgram_mode?g->lcd_cgram[g->lcd_address&63]:g->lcd_ddram[g->lcd_address&127]):
            (uint8_t)((g->now<g->lcd_busy?0x80:0)|(g->lcd_address&0x7f));
        g->lcd_nibble=g->lcd_read_half?(g->lcd_read&15):(g->lcd_read>>4);
    }
    if(!(c&0x80) && (old_c&0x80) && (c&0x40)) {
        bool complete=!g->lcd_four_bit || g->lcd_read_half;
        g->lcd_read_half=g->lcd_four_bit && !g->lcd_read_half;
        if(complete && (c&0x20) && g->now>=g->lcd_busy) {
            lcd_step(g,(g->lcd_control&2)!=0); g->lcd_busy=g->now+37000;
        }
    }
    if(!(c&0x80) && (old_c&0x80) && !(c&0x40)) {
        uint8_t nibble=p->latch[0]&15;
        if(!g->lcd_four_bit) lcd_byte(g,(uint8_t)(nibble<<4),(c&0x20)!=0);
        else if(!g->lcd_half) { g->lcd_write=(uint8_t)(nibble<<4); g->lcd_half=true; }
        else { g->lcd_half=false; lcd_byte(g,(uint8_t)(g->lcd_write|nibble),(c&0x20)!=0); }
        g->lcd_read_half=false;
    }
}
uint8_t emu_gpio_peek(const emu_gpio *g,uint8_t reg)
{
    unsigned index=(reg>>4)&1u, port=reg&3u;
    const emu_ppi *p=&g->ppi[index]; uint8_t input=0xff, mask;
    if(port==3) return 0xff; /* 8255 control is write-only; deterministic undriven policy. */
    if(index==0 && port==0) input=(uint8_t)(0xf0|g->lcd_nibble);
    if(index==0 && port==2) input=(uint8_t)(0xf0|(g->rtc.scl?8:0)|(g->rtc.sda?4:0)|
        (g->adapter.enabled?((g->adapter.avr.data[0x36]>>2)&3):
        (g->input_count?2:0)|((g->active && ((g->shift>>g->bit)&1u))?1:0)));
    mask=port==0?((p->control&0x10)?0xff:0):port==1?((p->control&2)?0xff:0):c_mask(p);
    return (uint8_t)((input&mask)|(p->latch[port]&(uint8_t)~mask));
}
emu_result emu_gpio_access(emu_gpio *g,uint8_t reg,emu_direction direction,uint8_t *data)
{
    unsigned index=(reg>>4)&1u, port=reg&3u;
    emu_ppi *p=&g->ppi[index]; uint8_t before=lcd_pins(&g->ppi[0]);
    if(direction==EMU_READ) { *data=emu_gpio_peek(g,reg); return EMU_OK; }
    if(port<3) p->latch[port]=*data;
    else if(*data&0x80) {
        if(*data&0x64) return EMU_UNIMPLEMENTED; /* Modes 1/2 require handshake model. */
        p->control=*data; memset(p->latch,0,sizeof p->latch);
    } else {
        uint8_t bit=(uint8_t)(1u<<((*data>>1)&7u));
        if(*data&1) p->latch[2]|=bit; else p->latch[2]&=(uint8_t)~bit;
    }
    if(index==0) wires(g,before);
    return EMU_OK;
}
