/* Rev4 register/raster rules derived from VERA RTL (c) 2022 Frank van den Hoef,
 * MIT; reference revision and notice in third_party/vera-reference. */
#include "jre8emu/vera.h"
#include "jre8emu/video.h"
#include <string.h>

void emu_vera_reset(emu_vera *v)
{
    emu_audio_output output=v->audio.output;
    void *context=v->audio.output_context;
    emu_audio_init(&v->audio,v->now);
    v->audio.output=output; v->audio.output_context=context;
    memset(v->address,0,sizeof v->address);
    memset(v->address_high,0,sizeof v->address_high);
    memset(v->regs,0,sizeof v->regs);
    memset(v->composer,0,sizeof v->composer);
    v->composer[0][1]=128; v->composer[0][2]=128;
    v->composer[1][1]=160; v->composer[1][3]=240;
    memset(v->vram,0,sizeof v->vram);
    v->ctrl=0; v->spi_ctrl=0; v->spi_received=0xff; v->spi_sending=0xff;
    v->spi_busy=false; v->spi_deadline=0;
    v->raster_next=v->now+32000; v->line_irq_at=0; v->frames=0;
    v->raster_line=v->composer_line=v->composer_previous=v->render_y=0;
    v->collision_frame=v->collisions=0; v->render_started=false;
    v->sprite_attrs_dirty=true; v->collision_armed=false;
    emu_sd_select(&v->card,false);
}

void emu_vera_init(emu_vera *v)
{
    memset(v,0,sizeof *v); emu_sd_init(&v->card); emu_vera_reset(v);
}

static void render_collisions(emu_vera *v)
{
    unsigned i,seen=0;
    if(v->sprite_attrs_dirty) {
        v->collision_armed=false;
        for(i=0;i<128;++i) {
            unsigned a=v->vram[0x1fc06+i*8],mask=a>>4;
            if(!(a&12)) continue;
            if(mask&seen) v->collision_armed=true;
            seen|=mask;
        }
        v->sprite_attrs_dirty=false;
    }
    if(v->collision_armed) {
        uint16_t line[EMU_VIDEO_WIDTH];
        v->collision_frame|=emu_vera_sprite_line(v,v->render_y>>7,line);
    }
}
static emu_result raster_edge(emu_vera *v)
{
    unsigned previous=v->composer_line;
    unsigned irqline=v->regs[8]|((v->regs[6]&128u)<<1);
    unsigned start=v->composer[1][2]*2,stop=v->composer[1][3]*2;
    /* 25 MHz, 800 clocks/line, 525 lines/field. composer starts the next
     * render frame one scanline early (physical end of line 523). Follow its
     * independent counter and 40ns registered LINE -> ISR delay from rev4 RTL. */
    v->composer_previous=(uint16_t)previous;
    v->composer_line=(uint16_t)(v->raster_line==523?0:previous+1);
    if(previous==irqline) {
        if(UINT64_MAX-v->raster_next<40) return EMU_OVERFLOW;
        v->line_irq_at=v->raster_next+40;
    }
    if(!v->render_started && v->composer_line>=start) {
        v->render_started=true; v->render_y=0; render_collisions(v);
    } else if((v->render_y>>7)<480 && previous>=start && previous<stop) {
        v->render_y=(uint16_t)(v->render_y+v->composer[0][2]); render_collisions(v);
    }
    if(v->raster_line==479) {
        ++v->frames; v->regs[7]|=1;
        v->collisions=v->collision_frame; v->collision_frame=0;
        if(v->collisions) v->regs[7]|=4;
    }
    if(v->raster_line==523) v->render_started=false;
    v->raster_line=(uint16_t)((v->raster_line+1)%525);
    if(UINT64_MAX-v->raster_next<32000) return EMU_OVERFLOW;
    v->raster_next+=32000;
    return EMU_OK;
}
bool emu_vera_irq(const emu_vera *v)
{
    unsigned status=(v->regs[7]&7u)|(v->audio.count<1024?8u:0u);
    return (status&v->regs[6]&15u)!=0;
}
emu_result emu_vera_advance(emu_vera *v,emu_tick until)
{
    if(until<v->now) return EMU_BAD_TIME;
    { emu_result result=emu_audio_advance(&v->audio,until);
      if(result!=EMU_OK) return result; }
    while(v->raster_next<=until || (v->line_irq_at && v->line_irq_at<=until)) {
        if(v->line_irq_at && v->line_irq_at<=until && v->line_irq_at<v->raster_next) {
            v->regs[7]|=2; v->line_irq_at=0;
        } else {
            emu_result result=raster_edge(v); if(result!=EMU_OK) return result;
        }
    }
    if(v->spi_busy && v->spi_deadline<=until) {
        v->spi_received=emu_sd_transfer(&v->card,v->spi_sending,v->spi_deadline);
        v->spi_busy=false;
    }
    v->now=until; return EMU_OK;
}

static emu_result spi_start(emu_vera *v,uint8_t data)
{
    /* Conservative byte deadline, like X16's 10-clock guard band. Physical
     * CDC phase/latency is not verified. Slow divider comes from rev4 RTL. */
    emu_tick duration=(v->spi_ctrl&2)?25600:800;
    if(v->spi_busy) return EMU_OK; /* Writes during a transfer do not restart it. */
    if(UINT64_MAX-v->now<duration) return EMU_OVERFLOW;
    v->spi_deadline=v->now+duration; v->spi_busy=true; v->spi_sending=data;
    return EMU_OK;
}

static void increment(emu_vera *v,unsigned port)
{
    static const uint16_t steps[]={0,1,2,4,8,16,32,64,128,256,512,40,80,160,320,640};
    uint32_t step=steps[v->address_high[port]>>4];
    v->address[port]=(v->address[port]+((v->address_high[port]&8)?(0x20000u-step):step))&0x1ffffu;
}

emu_result emu_vera_peek(const emu_vera *v,uint8_t reg,uint8_t *data)
{
    unsigned port=v->ctrl&1u;
    reg&=31;
    switch(reg) {
    case 0: *data=(uint8_t)v->address[port]; break;
    case 1: *data=(uint8_t)(v->address[port]>>8); break;
    case 2: *data=(uint8_t)((v->address_high[port]&0xf8u)|((v->address[port]>>16)&1u)); break;
    case 3: case 4:
        *data=v->vram[v->address[reg-3]]; break;
    case 5: *data=v->ctrl; break;
    case 6: case 8: {
        unsigned scan=(v->composer_previous&512)?511:(v->composer_line&511);
        *data=reg==6?(uint8_t)((v->regs[6]&0x8f)|((scan&256)>>2)):(uint8_t)scan;
        break;
    }
    case 7: *data=(uint8_t)((v->regs[7]&7)|(v->audio.count<1024?8:0)|(v->collisions<<4)); break;
    case 9: case 10: case 11: case 12:
        *data=v->composer[(v->ctrl>>1)&1u][reg-9]; break;
    case 0x1b: *data=emu_audio_status(&v->audio); break;
    case 0x1c: *data=v->audio.rate; break;
    case 0x1d: *data=0; break; /* Rev4 top.v explicitly returns zero. */
    case 0x1e: *data=v->spi_received; break;
    case 0x1f: *data=(uint8_t)(v->spi_ctrl|(v->spi_busy?0x80u:0u)); break;
    default: *data=v->regs[reg]; break;
    }
    return EMU_OK;
}

emu_result emu_vera_access(emu_vera *v,uint8_t reg,emu_direction direction,uint8_t *data)
{
    unsigned port=v->ctrl&1u;
    emu_result result;
    reg&=31;
    if(direction==EMU_READ) {
        result=emu_vera_peek(v,reg,data);
        if(result!=EMU_OK) return result;
        if(reg==3 || reg==4) increment(v,reg-3);
        if(reg==0x1e && (v->spi_ctrl&5)==5) return spi_start(v,0xff);
        return EMU_OK;
    }
    switch(reg) {
    case 0: v->address[port]=(v->address[port]&0x1ff00u)|*data; break;
    case 1: v->address[port]=(v->address[port]&0x100ffu)|((uint32_t)*data<<8); break;
    case 2:
        v->address[port]=(v->address[port]&0xffffu)|((uint32_t)(*data&1u)<<16);
        v->address_high[port]=*data&0xf9; break;
    case 3: case 4:
        port=reg-3;
        v->vram[v->address[port]]=*data;
        if(v->address[port]>=0x1f9c0 && v->address[port]<0x1fa00)
            emu_audio_attr(&v->audio,v->address[port]-0x1f9c0,*data);
        if(v->address[port]>=0x1fc00) v->sprite_attrs_dirty=true;
        if(v->address[port]>=0x1fa00 && v->address[port]<0x1fc00 && (v->address[port]&1))
            v->vram[v->address[port]]&=15;
        increment(v,port); break;
    case 5:
        if(*data&0x80) emu_vera_reset(v);
        else v->ctrl=*data&3; /* Rev4 has one DCSEL bit; reserved bits are ignored. */
        break;
    case 6:
        v->regs[reg]=*data&0x8f; break;
    case 7: v->regs[7]&=(uint8_t)~(*data&7); break;
    case 0x11: case 0x13: case 0x18: case 0x1a:
        v->regs[reg]=*data&15; break; /* Scroll registers expose twelve bits. */
    case 9: case 10: case 11: case 12:
        if(reg==9 && !(v->ctrl&2)) {
            if((*data&3)>1) return EMU_UNIMPLEMENTED; /* Composite/interlace clocks are not VGA. */
            v->composer[0][0]=*data&0x77;
        } else v->composer[(v->ctrl>>1)&1u][reg-9]=*data;
        break;
    case 0x1b: emu_audio_control(&v->audio,*data); break;
    case 0x1c: v->audio.rate=*data; break;
    case 0x1d: emu_audio_write(&v->audio,*data); break;
    case 0x1e: return spi_start(v,*data);
    case 0x1f:
        if(!v->spi_busy) {
            v->spi_ctrl=*data&7;
            emu_sd_select(&v->card,(*data&1)!=0);
        }
        break;
    default: v->regs[reg]=*data; break;
    }
    return EMU_OK;
}
