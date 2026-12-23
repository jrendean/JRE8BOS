/* Functional translation of rev4 PSG/PCM behavior; volume tables from VERA
 * RTL (c) 2022 Frank van den Hoef, MIT. See third_party/vera-reference.
 * Sample-level model: fixed noise sampling phases follow the RTL, while
 * register writes and output latency are still modeled at sample granularity. */
#include "jre8emu/audio.h"
#include <string.h>
static const uint16_t psg_volume[]={
    0,14,15,16,16,17,19,20,21,22,23,25,26,28,30,32,
    33,35,38,40,42,45,47,50,53,57,60,64,67,71,76,80,
    85,90,95,101,107,114,120,128,135,143,152,161,170,181,191,203,
    215,228,241,256,271,287,304,322,341,362,383,406,430,456,483,512
};
static const uint8_t pcm_volume[]={0,2,4,6,8,10,12,16,21,27,35,45,59,76,99,128};
static uint16_t lfsr_step(uint16_t value)
{ return (uint16_t)((value<<1)|(((value>>1)^(value>>2)^(value>>4)^(value>>15))&1)); }
static uint16_t lfsr_back(uint16_t value)
{ return (uint16_t)((value>>1)|(((value^(value>>2)^(value>>3)^(value>>5))&1u)<<15)); }
void emu_audio_init(emu_audio *a,emu_tick now)
{
    unsigned i,j;
    memset(a,0,sizeof *a); a->next=now+20480; a->lfsr=1;
    for(i=0;i<16;++i) {
        uint16_t value=(uint16_t)(1u<<i);
        for(j=0;j<512;++j) value=lfsr_step(value);
        a->jump[i]=value;
    }
}
uint8_t emu_audio_status(const emu_audio *a)
{ return (uint8_t)(a->control|(a->count==4095?128:0)|(a->count==0?64:0)); }
void emu_audio_control(emu_audio *a,uint8_t value)
{
    a->control=value&63;
    if(value&128) { a->head=a->count=0; a->pcm_left=a->pcm_right=0; }
}
void emu_audio_write(emu_audio *a,uint8_t value)
{
    if(a->count<4095) { a->fifo[(a->head+a->count)&4095]=value; ++a->count; }
}
static unsigned take(emu_audio *a)
{
    unsigned value=a->fifo[a->head]; a->head=(a->head+1)&4095; --a->count; return value;
}
static int32_t pcm_sample(emu_audio *a,bool wide)
{
    unsigned value=take(a);
    if(wide) value|=take(a)<<8; else value<<=8;
    return value>=32768?(int32_t)value-65536:(int32_t)value;
}
static int16_t output_sample(int32_t value)
{
    /* The rev4 mixer is 24 bits. Convert the combined signed sample to 16-bit
     * host PCM with no per-channel normalization that would change mixing. */
    value/=256;
    return (int16_t)(value>32767?32767:value< -32768?-32768:value);
}
emu_result emu_audio_advance(emu_audio *a,emu_tick until,const uint8_t *psg)
{
    while(a->next<=until) {
        unsigned i,noise=0,noise_clocks=0,previous=a->rate_phase;
        uint16_t jumped=0,noise_lfsr=0;
        int32_t left=0,right=0;
        bool wide=(a->control&32)!=0,stereo=(a->control&16)!=0;
        unsigned needed=(wide?2u:1u)*(stereo?2u:1u);
        /* Jump the free-running 25 MHz LFSR by 512 clocks per output sample. */
        for(i=0;i<16;++i) if(a->lfsr&(1u<<i)) jumped^=a->jump[i];
        a->lfsr=jumped;
        for(i=0;i<16;++i) {
            const uint8_t *r=psg+i*4; unsigned phase=a->phase[i],wave=r[3]>>6,signal;
            unsigned next=(r[2]&192)?(phase+r[0]+((unsigned)r[1]<<8))&0x1ffff:0;
            int32_t sample;
            if(wave==0) signal=(phase>>10)>(r[3]&63u)?0:1023;
            else if(wave==1) signal=phase>>7;
            else if(wave==2) signal=(phase&0x10000)?(~(phase>>6)&1023):((phase>>6)&1023);
            else signal=a->noise[i];
            sample=((int32_t)signal-512)*(int32_t)psg_volume[r[2]&63];
            if(r[2]&64) left+=sample;
            if(r[2]&128) right+=sample;
            if((phase&0x10000) && !(next&0x10000)) {
                /* dacif raises next_sample after clock 512. PSG then uses one
                 * IDLE edge and five FETCH edges before CALC reads the last
                 * ten bits. Later channels each add five FETCH and one CALC.
                 * Start four clocks back to reconstruct channel zero's window. */
                if(!noise_clocks) {
                    unsigned back;
                    noise_lfsr=jumped;
                    for(back=0;back<4;++back) noise_lfsr=lfsr_back(noise_lfsr);
                }
                while(noise_clocks<10+6*i) {
                    noise=((noise<<1)|(noise_lfsr&1u))&1023;
                    noise_lfsr=lfsr_step(noise_lfsr);
                    ++noise_clocks;
                }
                a->noise[i]=(uint16_t)noise;
            }
            a->phase[i]=next;
        }
        a->rate_phase=(uint8_t)(a->rate_phase+a->rate);
        if((previous^a->rate_phase)&128) {
            /* rev4 tests FIFO empty in every FETCH state, before DONE can
             * publish the sample. An exactly exhausted FIFO cancels it too. */
            if(a->count>needed) {
                a->pcm_left=pcm_sample(a,wide);
                a->pcm_right=stereo?pcm_sample(a,wide):a->pcm_left;
            } else { a->head=(a->head+a->count)&4095; a->count=0; a->pcm_left=a->pcm_right=0; }
        } else if(!a->count) a->pcm_left=a->pcm_right=0;
        left+=a->pcm_left*pcm_volume[a->control&15];
        right+=a->pcm_right*pcm_volume[a->control&15];
        if(a->output) a->output(a->output_context,output_sample(left),output_sample(right));
        ++a->samples;
        if(UINT64_MAX-a->next<20480) return EMU_OVERFLOW;
        a->next+=20480;
    }
    return EMU_OK;
}
