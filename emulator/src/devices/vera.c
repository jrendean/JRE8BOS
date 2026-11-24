#include "jre8emu/vera.h"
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
    emu_sd_select(&v->card,false);
}

void emu_vera_init(emu_vera *v)
{
    memset(v,0,sizeof *v); emu_sd_init(&v->card); emu_vera_reset(v);
}

emu_result emu_vera_advance(emu_vera *v,emu_tick until)
{
    if(until<v->now) return EMU_BAD_TIME;
    { emu_result result=emu_audio_advance(&v->audio,until,v->vram+0x1f9c0);
      if(result!=EMU_OK) return result; }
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
    case 6: case 7: *data=v->regs[reg]; break;
    case 8: *data=(uint8_t)((v->now/32000)%525); break;
    case 9: case 10: case 11: case 12:
        *data=v->composer[(v->ctrl>>1)&1u][reg-9]; break;
    case 0x1b: *data=emu_audio_status(&v->audio); break;
    case 0x1c: *data=v->audio.rate; break;
    case 0x1d: return EMU_UNIMPLEMENTED; /* Write-only FIFO has no defined readback policy yet. */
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
        if(v->address[port]>=0x1fa00 && v->address[port]<0x1fc00 && (v->address[port]&1))
            v->vram[v->address[port]]&=15;
        increment(v,port); break;
    case 5:
        if(*data&0x80) emu_vera_reset(v);
        else if(*data&0x7c) return EMU_UNIMPLEMENTED; /* FX register banks not silently aliased. */
        else v->ctrl=*data&3;
        break;
    case 6:
        if(*data&15) return EMU_UNIMPLEMENTED; /* Raster/audio IRQ generation still pending. */
        v->regs[reg]=*data; break;
    case 7: v->regs[7]&=(uint8_t)~(*data&15); break;
    case 9: case 10: case 11: case 12:
        v->composer[(v->ctrl>>1)&1u][reg-9]=*data; break;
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
