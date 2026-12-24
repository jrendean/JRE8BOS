/* Registered rev4 composer/line-buffer timing, derived from Frank van den
 * Hoef's MIT VERA reference. See third_party/vera-reference. */
#include "jre8emu/vera.h"
#include "jre8emu/state.h"
#include <string.h>

void emu_scanout_init(emu_vera *v)
{
    emu_scanout *p=&v->scanout;
    memset(p,0,sizeof *p); p->clock=v->now+40; p->erase_index=159;
    p->coord_x[0]=p->coord_x[1]=800;
}
static unsigned layer_index(unsigned x)
{ return x<512?x:512+(x&255); }
static void r48_bus_tick(emu_vera *v)
{
    emu_fx_memory memory={0}; bool access=v->fx.ib_access;
    uint32_t address=v->fx.ib_address;
    uint8_t read=access?v->vram[address]:v->fx_read;
    if(access) emu_fx_memory_output(&v->fx,&memory);
    v->fx_pending.vram=v->fx_read;
    emu_fx_tick(&v->fx,&v->fx_pending);
    v->fx_pending.read=false; v->fx_pending.write=false; v->fx_read=read;
    if(access && memory.write) {
        unsigned base=memory.word*4;
        for(unsigned i=0;i<8;++i) if(memory.nibbles&(1u<<i)) {
            unsigned byte=base+i/2,shift=(i&1)*4;
            v->vram[byte]=(uint8_t)((v->vram[byte]&~(15u<<shift))|(((memory.data>>(i*4))&15)<<shift));
        }
        if(address>=0x1fc00) v->sprite_attrs[address-0x1fc00]=v->vram[address];
        else if(address>=0x1fa00) v->palette[address-0x1fa00]=v->vram[address]&((address&1)?15:255);
        else if(address>=0x1f9c0) emu_audio_attr(&v->audio,address-0x1f9c0,v->vram[address]);
    }
    for(unsigned i=0;i<2;++i) {
        v->address[i]=v->fx.address[i];v->address_high[i]=(uint8_t)(v->fx.flags[i]|(v->fx.address[i]>>16));
        v->bus.cache[i]=v->fx.data[i];
    }
}
void emu_scanout_tick(emu_vera *v)
{
    emu_scanout *p=&v->scanout;
    unsigned video=v->composer[0][0],x=p->x,y=v->raster_line,idx=p->scaled_x>>7;
    unsigned bank=p->bank,display_bank=!bank,next_bank=x==799?!bank:bank;
    unsigned hstart=v->composer[1][0]*4,hstop=v->composer[1][1]*4;
    unsigned vstart=v->composer[1][2]*2,vstop=v->composer[1][3]*2;
    bool hactive=x>=hstart && x<hstop,vactive=v->composer_previous>=vstart && v->composer_previous<vstop;
    unsigned color=v->composer[0][3],sprite=p->sprite_read,depth=(sprite>>8)&3;
    if(p->active) {
        color=0;
        if((video&64) && (sprite&255) && depth==1) color=sprite&255;
        if((video&16) && p->layer_read[0]) color=p->layer_read[0];
        if((video&64) && (sprite&255) && depth==2) color=sprite&255;
        if((video&32) && p->layer_read[1]) color=p->layer_read[1];
        if((video&64) && (sprite&255) && depth==3) color=sprite&255;
    }
    if(p->coord_x[1]<640 && p->coord_y[1]<480) {
        p->frame[p->coord_y[1]*640+p->coord_x[1]]=(uint16_t)((video&3)?p->palette:0);
        p->valid=true;
    }
    p->coord_x[1]=p->coord_x[0]; p->coord_y[1]=p->coord_y[0];
    p->coord_x[0]=(uint16_t)x; p->coord_y[0]=(uint16_t)y;
    const uint8_t *palette=v->profile!=EMU_VERA_REV4?v->palette:v->vram+0x1fa00;
    p->palette=(uint16_t)(palette[color*2]|((palette[color*2+1]&15)<<8));
    /* All RAM ports read before writes. At a bank switch the output mux
     * selects the other bank's registered read from this same edge. */
    for(unsigned i=0;i<2;++i) p->layer_read[i]=p->layers[i][idx&512?display_bank:!next_bank][layer_index(idx&1023)];
    p->sprite_read=p->sprites[!next_bank][idx&1023];
    uint16_t switched_dest=p->sprites[next_bank][idx&1023];
    emu_graphics_inputs in={0};
    in.regs[0]=v->regs+13; in.regs[1]=v->regs+20;
    in.vram=v->vram; in.attrs=v->profile!=EMU_VERA_REV4?v->sprite_attrs:v->vram+0x1fc00;
    in.r48=v->profile!=EMU_VERA_REV4;
    in.layers[0]=p->layers[0][bank]; in.layers[1]=p->layers[1][bank]; in.sprites=p->sprites[bank];
    in.line=p->scaled_y>>7; in.enabled[0]=(video&16)!=0; in.enabled[1]=(video&32)!=0;
    in.start=p->start; in.frame_done=x==799 && y==479;
    in.cpu=v->profile!=EMU_VERA_REV4?v->fx.ib_access:(p->cpu_slots&1)!=0;
    in.cpu_addr=v->profile!=EMU_VERA_REV4?v->fx.ib_address>>2:(v->bus.delay==3 && v->bus.write?v->bus.address:v->bus.fetch_address)>>2;
    p->cpu_slots>>=1;
    for(unsigned i=0;i<2;++i) {
        emu_layer_engine *l=&p->engine.layer[i];
        if(l->write) l->write_index=(uint16_t)layer_index(l->write_index);
    }
    if(p->engine.sprite.irq) v->regs[7]|=4;
    emu_graphics_tick(&p->engine,&in);
    if(next_bank!=bank) { p->sprite_read=p->engine.sprite.dest; p->engine.sprite.dest=switched_dest; }
    v->collision_frame=p->engine.sprite.collisions;
    if(in.frame_done) v->collisions=p->engine.sprite.frame_collisions;
    if(p->erase) for(unsigned i=0;i<4;++i) p->sprites[display_bank][p->erase_index*4+i]=0;
    p->erase=false;
    if(x==639) { p->erase_index=0; p->erase=true; }
    else if(p->erase_index!=159) { ++p->erase_index; p->erase=true; }
    p->start=false;
    if(p->next_line) {
        if(!p->vertical && v->composer_line>=vstart) { p->vertical=true; p->scaled_y=0; p->start=true; }
        else if((p->scaled_y>>7)<480 && vactive) { p->scaled_y=(uint16_t)(p->scaled_y+v->composer[0][2]); p->start=true; }
    }
    if(x==799 && y==523) { p->vertical=false; p->field=true; }
    p->next_line=x==799; p->active=hactive && vactive;
    if(hactive && (p->scaled_x>>7)<640) p->scaled_x=(p->scaled_x+v->composer[0][1])&0x1ffff;
    if(x==799) p->scaled_x=0;
    p->bank=next_bank!=0; p->x=(uint16_t)(x==799?0:x+1);
    v->render_started=p->vertical; v->render_y=p->scaled_y;
    if(v->profile!=EMU_VERA_REV4) { r48_bus_tick(v); return; }
    /* The CPU register stage is followed by IB write, prefetch read and
     * result-latch edges. Dedicated palette/attribute RAM is read-before-write. */
    emu_vera_bus *b=&v->bus;
    if(b->delay==3 && b->write) {
        uint8_t value=b->value;
        v->vram[b->address]=value;
        if(b->address>=0x1f9c0 && b->address<0x1fa00) emu_audio_attr(&v->audio,b->address-0x1f9c0,value);
    }
    if(b->delay==2) b->latch=v->vram[b->fetch_address];
    if(b->delay==1) b->cache[b->port]=b->latch;
    if(b->delay) --b->delay;
}
void emu_scanout_state(emu_scanout *p,emu_state_stream *s)
{
#define F(M,W) EMU_FIELD(emu_scanout,M,W)
#define B(M) EMU_BOOL(emu_scanout,M)
    static const emu_state_field fields[]={F(clock,8),F(scaled_x,4),F(x,2),F(scaled_y,2),F(layer_read,2),
        F(sprite_read,2),F(palette,2),F(coord_x,2),F(coord_y,2),F(layers,1),F(erase_index,1),F(cpu_slots,1),
        F(sprites,2),F(frame,2),B(bank),B(next_line),B(start),B(vertical),B(active),B(valid),B(erase),B(field)};
#undef F
#undef B
#define F(M,W) EMU_FIELD(emu_layer_engine,M,W)
#define B(M) EMU_BOOL(emu_layer_engine,M)
    static const emu_state_field layer[]={F(map_data,4),F(tile_data,4),F(render_data,4),F(bus_addr,2),F(bitmap_addr,2),
        F(lb_index,2),F(write_index,2),F(state,1),F(htile,1),F(word,1),F(next_map,1),F(render_map,1),F(xcnt,1),F(write_data,1),
        B(strobe),B(render_start),B(busy),B(write)};
#undef F
#undef B
#define F(M,W) EMU_FIELD(emu_sprite_engine,M,W)
#define B(M) EMU_BOOL(emu_sprite_engine,M)
    static const emu_state_field sprite[]={F(attr,4),F(low,4),F(high,4),F(render_data,4),F(timer,2),F(bus_addr,2),
        F(index,2),F(dest,2),F(find_state,1),F(sprite_index,1),F(state,1),F(xcnt,1),F(line,1),F(collisions,1),F(frame_collisions,1),
        B(start),B(strobe),B(irq)};
#undef F
#undef B
    static const emu_state_field ram[]={EMU_FIELD(emu_graphics_engine,ram_data,4),EMU_BOOL(emu_graphics_engine,ack)};
    EMU_FIELDS(s,p,fields);
    for(unsigned i=0;i<2;++i) {
        emu_layer_engine *l=&p->engine.layer[i]; EMU_FIELDS(s,l,layer);
        if(s->reading && (l->state>5 || l->bus_addr>32767 || l->bitmap_addr>32767 || l->lb_index>1023 || l->write_index>1023 || l->xcnt>31)) s->failed=true;
    }
    EMU_FIELDS(s,&p->engine.sprite,sprite); EMU_FIELDS(s,&p->engine,ram);
    emu_sprite_engine *g=&p->engine.sprite;
    if(s->reading && (p->x>799 || p->scaled_x>0x1ffff || p->palette>4095 || p->erase_index>159 || p->cpu_slots>7 ||
       p->coord_x[0]>800 || p->coord_x[1]>800 || p->coord_y[0]>524 || p->coord_y[1]>524 ||
       p->layer_read[0]>255 || p->layer_read[1]>255 || g->timer>798 || g->bus_addr>32767 || g->index>1023 ||
       g->find_state>3 || g->sprite_index>128 || g->state>3 || g->xcnt>63 || g->collisions>15 || g->frame_collisions>15)) s->failed=true;
    if(s->reading) for(unsigned n=0;n<640*480;++n) if(p->frame[n]>4095) s->failed=true;
}
