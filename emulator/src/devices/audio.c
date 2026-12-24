/* Functional translation of rev4 PSG/PCM behavior; volume tables from VERA
 * RTL (c) 2022 Frank van den Hoef, MIT. See third_party/vera-reference.
 * Registered 25 MHz PSG/PCM/BRAM/FIFO pipeline; the DAC callback receives
 * the stereo pair captured for I2S. Analog output is outside this model. */
#include "jre8emu/audio.h"
#include <string.h>
static const uint16_t psg_volume[]={
    0,14,15,16,16,17,19,20,21,22,23,25,26,28,30,32,
    33,35,38,40,42,45,47,50,53,57,60,64,67,71,76,80,
    85,90,95,101,107,114,120,128,135,143,152,161,170,181,191,203,
    215,228,241,256,271,287,304,322,341,362,383,406,430,456,483,512
};
static const uint8_t pcm_volume[]={0,2,4,6,8,10,12,16,21,27,35,45,59,76,99,128};
/* R48 source pin, changes and oracle are recorded with the VERA reference. */
static const uint16_t psg_volume_r48[]={
    0,4,8,12,16,17,18,20,21,22,23,25,26,28,30,31,
    33,35,37,40,42,45,47,50,53,56,60,63,67,71,75,80,
    85,90,95,101,107,113,120,127,135,143,151,160,170,180,191,202,
    214,227,241,255,270,286,303,321,341,361,382,405,429,455,482,511
};
static const uint8_t pcm_volume_r48[]={0,1,2,3,4,5,6,8,11,14,18,23,30,38,49,64};
static int32_t shift_signed(int32_t value,unsigned bits)
{ int32_t divisor=(int32_t)(1u<<bits),out=value/divisor; return out-(value<0 && value%divisor!=0); }
static uint16_t lfsr_step(uint16_t value)
{ return (uint16_t)((value<<1)|(((value>>1)^(value>>2)^(value>>4)^(value>>15))&1)); }
static uint16_t lfsr_back(uint16_t value)
{ return (uint16_t)((value>>1)|(((value^(value>>2)^(value>>3)^(value>>5))&1u)<<15)); }
void emu_audio_init(emu_audio *a,emu_tick now)
{
    unsigned i,j;
    memset(a,0,sizeof *a); a->next=now+20520; a->lfsr=1; a->pipe.clock=now+40; a->pipe.now=now;
    for(i=0;i<16;++i) {
        uint16_t value=(uint16_t)(1u<<i);
        for(j=0;j<512;++j) value=lfsr_step(value);
        a->jump[i]=value;
    }
}
uint8_t emu_audio_status(const emu_audio *a)
{ return (uint8_t)(a->control|(a->count==4095?128:0)|(a->count==0?64:0)); }
void emu_audio_control(emu_audio *a,uint8_t value)
{ a->control=value&63; if(value&128) a->pipe.reset_pending=true; }
void emu_audio_write(emu_audio *a,uint8_t value)
{ a->pipe.write_value=value; a->pipe.write_pending=true; }
void emu_audio_attr(emu_audio *a,unsigned index,uint8_t value)
{ a->pipe.attr_index=(uint8_t)(index&63); a->pipe.attr_value=value; a->pipe.attr_pending=true; }
static int32_t signed_sample(unsigned value)
{ return value>=32768?(int32_t)value-65536:(int32_t)value; }
static int16_t output_sample(int32_t value)
{
    /* Discard low bits of signed 24-bit I2S, including negative fractions. */
    value=value<0?-((-value+255)/256):value/256;
    return (int16_t)(value>32767?32767:value< -32768?-32768:value);
}
static unsigned next_phase(const emu_audio_pipeline *p)
{ return (p->attr&0xc00000)?(p->read_phase+(p->attr&65535))&0x1ffff:0; }
static void psg_edge(emu_audio *a,bool sample)
{
    emu_audio_pipeline *p=&a->pipe;
    unsigned rd=p->attrs[p->channel*4+(p->byte&3)],phase=a->phase[p->channel],noise=a->noise[p->channel];
    if(p->work_write) {
        unsigned next=next_phase(p);
        a->phase[p->work_index]=next;
        unsigned noise_value=a->r48?(a->lfsr>>1)&63:p->noise_shift;
        a->noise[p->work_index]=(uint16_t)((p->read_phase&0x10000) && !(next&0x10000)?noise_value:p->read_noise);
    }
    p->work_write=false;
    if(!p->state) {
        p->left=p->accum_left; p->right=p->accum_right;
        if(sample) { p->state=1; p->channel=p->byte=0; p->accum_left=p->accum_right=0; }
    } else if(p->state==1) {
        if(p->byte==4) p->state=2;
        p->attr=(p->attr>>8)|((uint32_t)p->attr_read<<24); ++p->byte;
    } else {
        unsigned signal,wave=p->attr>>30;
        if(a->r48) {
            unsigned width=(p->attr>>24)&63;
            if(!wave) signal=(p->read_phase>>10)>width?0:63;
            else if(wave==1) signal=(p->read_phase>>11)^(~width&63);
            else if(wave==2) signal=((p->read_phase&0x10000)?(~(p->read_phase>>10)&63):((p->read_phase>>10)&63))^(~width&63);
            else signal=p->read_noise;
        } else {
            if(!wave) signal=(p->read_phase>>10)>((p->attr>>24)&63)?0:1023;
            else if(wave==1) signal=p->read_phase>>7;
            else if(wave==2) signal=(p->read_phase&0x10000)?(~(p->read_phase>>6)&1023):((p->read_phase>>6)&1023);
            else signal=p->read_noise;
        }
        int32_t scaled=((int32_t)signal-(a->r48?32:512))*(a->r48?psg_volume_r48:psg_volume)[(p->attr>>16)&63];
        if(a->r48) scaled=shift_signed(scaled,3);
        if(p->attr&0x400000) p->accum_left+=scaled;
        if(p->attr&0x800000) p->accum_right+=scaled;
        p->work_index=p->channel; p->work_write=true;
        p->state=p->channel==15?0:1; p->byte=0; p->channel=(uint8_t)((p->channel+1)&15);
    }
    p->attr_read=(uint8_t)rd; p->read_phase=phase; p->read_noise=(uint16_t)noise;
    if(p->attr_pending) { p->attrs[p->attr_index]=p->attr_value; p->attr_pending=false; }
    p->noise_shift=(uint16_t)(a->r48?(lfsr_step(a->lfsr)>>1)&63:((p->noise_shift<<1)|(a->lfsr&1))&1023);
    a->lfsr=lfsr_step(a->lfsr);
}
static void pcm_edge(emu_audio *a,bool sample)
{
    emu_audio_pipeline *p=&a->pipe;
    unsigned old_state=p->pcm_state,count=a->count,head=a->head;
    bool read=false,wide=(a->control&32)!=0,stereo=(a->control&16)!=0;
    bool new_sample=p->trigger && p->rate_bit!=(a->rate_phase>>7);
    p->scaled_left=a->pcm_left*(a->r48?pcm_volume_r48:pcm_volume)[a->control&15];
    p->scaled_right=a->pcm_right*(a->r48?pcm_volume_r48:pcm_volume)[a->control&15];
    if(!old_state) {
        if(!count) a->pcm_left=a->pcm_right=0;
        if(new_sample && count) { p->pcm_sample_left=p->pcm_sample_right=0; p->pcm_state=1; read=true; }
    } else if(old_state==1) {
        p->pcm_sample_left=(uint16_t)((p->pcm_sample_left&0xff00)|p->pcm_read);
        p->pcm_state=wide?2:stereo?3:5; read=wide||stereo;
    } else if(old_state==2) {
        p->pcm_sample_left=(uint16_t)((p->pcm_sample_left&255)|((unsigned)p->pcm_read<<8));
        p->pcm_state=stereo?3:5; read=stereo;
    } else if(old_state==3) {
        p->pcm_sample_right=(uint16_t)((p->pcm_sample_right&0xff00)|p->pcm_read);
        p->pcm_state=wide?4:5; read=wide;
    } else if(old_state==4) {
        p->pcm_sample_right=(uint16_t)((p->pcm_sample_right&255)|((unsigned)p->pcm_read<<8)); p->pcm_state=5;
    } else {
        a->pcm_left=signed_sample(wide?p->pcm_sample_left:(p->pcm_sample_left&255)<<8);
        a->pcm_right=stereo?signed_sample(wide?p->pcm_sample_right:(p->pcm_sample_right&255)<<8):a->pcm_left;
        p->pcm_state=0;
    }
    if(old_state!=5 && !count) { p->pcm_state=0; read=false; }
    if(p->reset_pending) { a->head=a->count=0; p->pcm_read=0; }
    else {
        if(read && count) { p->pcm_read=a->fifo[head]; a->head=(head+1)&4095; --a->count; }
        if(p->write_pending && count<4095) { a->fifo[(head+count)&4095]=p->write_value; ++a->count; }
    }
    p->reset_pending=p->write_pending=false; p->trigger=sample;
    if(sample) { p->rate_bit=a->rate_phase>>7; a->rate_phase=(uint8_t)(a->rate_phase+a->rate); }
}
emu_result emu_audio_advance(emu_audio *a,emu_tick until)
{
    emu_audio_pipeline *p=&a->pipe;
    if(until<p->now) return EMU_BAD_TIME;
    if(until>UINT64_MAX-20520) return EMU_OVERFLOW;
    while(p->clock<=until) {
        bool sample=p->clock==a->next;
        if(sample) {
            p->dac_left=a->r48?(p->left+shift_signed(p->scaled_left,6))*128:p->left+p->scaled_left;
            p->dac_right=a->r48?(p->right+shift_signed(p->scaled_right,6))*128:p->right+p->scaled_right;
            if(a->output) a->output(a->output_context,output_sample(p->dac_left),output_sample(p->dac_right));
            ++a->samples; a->next+=20480;
        }
        psg_edge(a,sample); pcm_edge(a,sample); p->clock+=40;
    }
    p->now=until; return EMU_OK;
}
emu_result emu_audio_legacy(emu_audio *a,emu_tick now,const uint8_t *psg)
{
    emu_audio_pipeline *p=&a->pipe; unsigned i; uint16_t history=a->lfsr;
    if(a->next<=now || a->next<20480 || a->next-now>20480 || now>UINT64_MAX-20520) return EMU_INVALID;
    if(a->pcm_left< -32768 || a->pcm_left>32767 || a->pcm_right< -32768 || a->pcm_right>32767) return EMU_INVALID;
    for(i=0;i<16;++i) if(a->phase[i]>0x1ffff || a->noise[i]>1023) return EMU_INVALID;
    memset(p,0,sizeof *p); memcpy(p->attrs,psg,64);
    for(i=0;i<10;++i) history=lfsr_back(history);
    for(i=0;i<10;++i) { p->noise_shift=(uint16_t)(((p->noise_shift<<1)|(history&1))&1023); history=lfsr_step(history); }
    for(emu_tick clock=a->next-20480+40;clock<=now;clock+=40) {
        p->noise_shift=(uint16_t)(((p->noise_shift<<1)|(a->lfsr&1))&1023); a->lfsr=lfsr_step(a->lfsr);
    }
    p->now=now; p->clock=now+((a->next%40+39-now%40)%40)+1; a->next+=40;
    p->read_phase=a->phase[0]; p->read_noise=a->noise[0]; p->rate_bit=a->rate_phase>>7;
    p->scaled_left=a->pcm_left*pcm_volume[a->control&15]; p->scaled_right=a->pcm_right*pcm_volume[a->control&15];
    return EMU_OK;
}
