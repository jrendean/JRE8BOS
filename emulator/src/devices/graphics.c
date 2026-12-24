/* Rev4 graphics pipelines derived from Frank van den Hoef's VERA RTL (2022,
 * MIT), pinned in third_party/vera-reference. Explicit register transitions
 * retain RAM/acknowledgement and pixel-pipeline delays. */
#include "jre8emu/graphics.h"

static uint32_t word(const uint8_t *ram,unsigned address)
{ address&=0x1fffc; return ram[address]|((uint32_t)ram[address+1]<<8)|((uint32_t)ram[address+2]<<16)|((uint32_t)ram[address+3]<<24); }
static unsigned pixel(uint32_t data,unsigned x,unsigned depth)
{
    unsigned bpp=1u<<depth,bit=x*bpp;
    return (data>>(8*(bit/8)+(8-bpp-bit%8)))&((1u<<bpp)-1);
}
static unsigned color(unsigned value,unsigned offset)
{ return value && value<16?value+(offset&15)*16:value; }
static void layer_tick(emu_layer_engine *p,const uint8_t *r,unsigned line,bool start,bool ack,uint32_t bus,bool r48)
{
    unsigned depth=r[0]&3,bitmap=r[0]&4,tw=r[2]&1,th=(r[2]>>1)&1,bpp=1u<<depth;
    unsigned hscroll=r[3]+((r[4]&15u)<<8),sy=(line+r[5]+((r[6]&15u)<<8))&4095;
    unsigned width=8u<<tw,height=8u<<th,mapw=32u<<((r[0]>>4)&3),maph=32u<<(r[0]>>6);
    unsigned scrolled=(p->htile+(hscroll>>(tw?4:3)))&255;
    unsigned map=((sy/(height))&(maph-1))*mapw+(scrolled&(mapw-1));
    unsigned attr=(p->map_data>>((map&1)*16))&65535;
    unsigned y=(depth && (attr&0x800)?~sy:sy)&(height-1);
    unsigned ppw=bitmap?32/bpp:depth<2?width:32/bpp;
    unsigned lines=bitmap?1:32/(width*bpp); if(!lines) lines=1;
    unsigned words=bitmap?1:width*bpp/32; if(!words) words=1;
    bool done=(p->lb_index>>7)==5,busy=p->busy,write=false;
    unsigned xnext=p->xcnt,lbnext=p->lb_index,wi=p->write_index,wd=p->write_data;
    if(!done && (p->busy || p->render_start)) {
        if(p->xcnt==ppw-1) { busy=false; xnext=0; } else xnext=p->xcnt+1;
        if(p->render_start) { xnext=1; busy=true; }
        unsigned x=depth && (p->render_map&4)?(~p->xcnt&15):p->xcnt;
        x&=depth==0?31:depth==1?15:depth==2?7:3;
        if(r48 && depth==1 && !bitmap && !tw) x&=7;
        unsigned value=pixel(p->render_data,x,depth);
        if(!depth && !bitmap) value=(r[0]&8)?(value?p->render_map:0):(value?(p->render_map&15):(p->render_map>>4));
        else if(depth) value=color(value,(p->render_map>>4)|((r48 && (r[0]&8))?8:0));
        wi=p->lb_index; wd=value; write=true; lbnext=(p->lb_index+1)&1023;
    }
    if(start) { xnext=0; busy=false; lbnext=bitmap?0:(0-(hscroll&(width-1)))&1023; }
    bool launch=false;
    switch(p->state) {
    case 1: p->bus_addr=(uint16_t)(((unsigned)r[1]*128+(map>>1))&32767); p->strobe=true; p->state=2; break;
    case 2: if(ack) { p->map_data=bus; p->strobe=false; p->state=3; } break;
    case 3: {
        unsigned tile=attr&(depth?1023:255),w=(depth && (attr&0x400)?~p->word:p->word)&(words-1);
        unsigned address=(r[2]&0xfcu)*128+tile*width*height*bpp/32+y*width*bpp/32+w;
        p->bus_addr=bitmap?p->bitmap_addr:(uint16_t)(address&32767);
        p->bitmap_addr=(uint16_t)((p->bitmap_addr+1)&32767); p->strobe=true; p->state=4; break;
    }
    case 4: if(ack) { p->tile_data=bus; p->strobe=false; p->next_map=(uint8_t)(attr>>8); p->state=5; } break;
    case 5:
        if(!busy) {
            p->render_data=lines==4?(p->tile_data>>(8*(y&3)))&255:lines==2?(p->tile_data>>(16*(y&1)))&65535:p->tile_data;
            p->render_map=bitmap?(uint8_t)((hscroll>>8)<<4):p->next_map; launch=true;
            if(bitmap) p->state=3;
            else if(p->word==words-1) { p->word=0; ++p->htile; p->state=(scrolled&1)?1:3; }
            else { ++p->word; p->state=3; }
        }
        if(done) p->state=0;
        break;
    default: break;
    }
    if(start) { p->state=bitmap?3:1; p->htile=p->word=0;
        p->bitmap_addr=(uint16_t)(((r[2]&0xfcu)*128+(line&511)*(tw?640:320)*bpp/32)&32767); }
    p->render_start=launch; p->busy=busy; p->xcnt=(uint8_t)xnext; p->lb_index=(uint16_t)lbnext;
    p->write_index=(uint16_t)wi; p->write_data=(uint8_t)wd; p->write=write;
}
typedef struct { unsigned attr_index,index,color,mask,depth; bool save_hi,save_lo,write; } sprite_outputs;
static sprite_outputs sprite_tick(emu_sprite_engine *s,unsigned line,bool start,bool frame,bool ack,uint32_t bus)
{
    sprite_outputs out={0}; unsigned idx=s->sprite_index,find=s->find_state,old_collisions=s->collisions;
    unsigned h=8u<<((s->attr>>30)&3),dy=(line-(s->attr&1023))&1023;
    bool next_start=false,busy=s->start || s->state!=0,timeout=s->timer==798;
    if(!find) {
        if(idx&128) find=3;
        else if(((s->attr>>18)&3) && dy<h) {
            if(!busy) { out.save_hi=true; find=1; }
        } else ++idx;
    } else if(find==1) { out.save_lo=true; find=0; next_start=true; ++idx; }
    if(start) { find=0; idx=0; next_start=false; } else if(timeout) find=3;
    out.attr_index=(idx&127)*2+(out.save_hi?0:1);
    unsigned state=s->state,x=s->xcnt,index=s->index; bool strobe=s->strobe;
    unsigned address=s->bus_addr,render=s->render_data,width=8u<<((s->high>>28)&3),mode=(s->low>>15)&1;
    unsigned high=s->high,low=s->low,mask=(high>>20)&15,depth=(high>>18)&3;
    out.index=s->index;
    unsigned px=((high&65536)?~s->xcnt:s->xcnt)&(mode?3:7);
    unsigned value=pixel(s->render_data,px,mode?3:2);
    out.color=color(value,high>>24); out.mask=mask; out.depth=depth;
    out.write=false;
    switch(state) {
    case 0:
        if(s->start) { index=(low>>16)&1023; strobe=true; state=1; }
        break;
    case 1: if(ack) { strobe=false; render=bus; state=2; } break;
    case 2:
        x=(s->xcnt+1)&63; index=(s->index+1)&1023;
        out.write=value && (depth>((s->dest>>8)&3u) || !(s->dest&255));
        if(s->index<640 && value && mask) s->collisions|=(uint8_t)((s->dest>>12)&mask);
        if((s->xcnt&(mode?3u:7u))==(mode?3u:7u)) {
            if(s->xcnt==width-1) { state=0; x=0; } else { strobe=true; state=1; }
        }
        break;
    case 3: strobe=false; break;
    default: break;
    }
    if((s->state==0 && s->start) || (s->state==2 && state==1)) {
        unsigned fx=((high&65536)?~x:x)&(width-1);
        address=(((low&4095)<<3)+(s->line*width+fx)/(mode?4:8))&32767;
    }
    if(start) { state=0; x=0; strobe=false; } else if(timeout) state=3;
    if(frame) { s->irq=old_collisions!=0; s->frame_collisions=(uint8_t)old_collisions; s->collisions=0; } else s->irq=false;
    if(out.save_hi) { s->high=s->attr; s->line=(uint8_t)((s->attr&0x20000)?h-1-dy:dy); }
    if(out.save_lo) s->low=s->attr;
    s->find_state=(uint8_t)find; s->sprite_index=(uint8_t)idx; s->start=next_start;
    s->state=(uint8_t)state; s->xcnt=(uint8_t)x; s->index=(uint16_t)index;
    s->strobe=strobe; s->bus_addr=(uint16_t)address; s->render_data=render;
    if(start) s->timer=0; else if(s->timer!=798) ++s->timer;
    return out;
}
void emu_graphics_tick(emu_graphics_engine *g,const emu_graphics_inputs *in)
{
    unsigned grant=4,address=0;
    if(in->cpu) { grant=0; address=in->cpu_addr&32767; }
    else for(unsigned i=0;i<3;++i) {
        bool request=i<2?g->layer[i].strobe && in->enabled[i]:g->sprite.strobe;
        if(request && !g->ack[i]) { grant=i+1; address=i<2?g->layer[i].bus_addr:g->sprite.bus_addr; break; }
    }
    sprite_outputs out=sprite_tick(&g->sprite,in->line,in->start,in->frame_done,g->ack[2],g->ram_data);
    uint16_t dest=in->sprites[g->sprite.index]; /* SRAM reads next index before writes. */
    g->sprite.attr=word(in->attrs,out.attr_index*4);
    if(out.write) in->sprites[out.index]=(uint16_t)(((g->sprite.dest>>12)|out.mask)<<12|(out.depth<<8)|out.color);
    g->sprite.dest=dest;
    for(unsigned i=0;i<2;++i) {
        emu_layer_engine *p=&g->layer[i]; if(p->write) in->layers[i][p->write_index]=p->write_data;
        layer_tick(p,in->regs[i],in->line,in->start,g->ack[i],g->ram_data,in->r48);
        g->ack[i]=grant==i+1;
    }
    g->ack[2]=grant==3; g->ram_data=word(in->vram,address*4);
}
