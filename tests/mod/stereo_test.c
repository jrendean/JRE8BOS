#include "../../src/apps/utils/app_pcm_mix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static app_pcm_voice voices[4];
static unsigned char voice_cache[4][APP_PCM_CACHE];
static void reset_voices(void) {
    unsigned char i;
    memset(voices,0,sizeof voices);
    for(i=0;i<4;++i) voices[i].cache=voice_cache[i];
}
static unsigned char samples[512],output[APP_PCM_BLOCK*2+2];
#ifdef MOD_STEREO_Z80_TEST
volatile unsigned int mod_stereo_test_failure;
volatile unsigned char mod_stereo_test_finished;
void mod_stereo_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_stereo_test_failure=__LINE__;mod_stereo_test_stop();}} while(0)
#endif
static unsigned char read_sample(unsigned long at,unsigned char* data,unsigned int n) {
    if(at>sizeof samples || n>sizeof samples-at) return 0;
    memcpy(data,samples+(unsigned int)at,n);return 1;
}
static int contribution(unsigned char sample,unsigned char volume) {
    int product=(int)(signed char)sample*((volume+2)/4);
    return product<0?-((-product+31)/32):product/32;
}
static void run(void) {
    unsigned int i,frame;unsigned char c,k,side,volume;int expected;
    assert(APP_PCM_CHANNELS==2);
    for(i=0;i<512;++i) samples[i]=(unsigned char)(i*37+i/128*19);
    reset_voices();
    for(c=0;c<4;++c) {
        voices[c].source=(unsigned int)c*128;voices[c].active=1;
        voices[c].end=voices[c].loop_length=128;voices[c].step=384;
    }
    for(k=0;k<12;++k) {
        for(c=0;c<4;++c) voices[c].volume=(unsigned char)((k*11+c*17)%65);
        memset(output,0xA5,sizeof output);
        assert(app_pcm_mix(voices,output+1,APP_PCM_BLOCK,read_sample));
        assert(output[0]==0xA5 && output[sizeof output-1]==0xA5);
        for(i=0;i<APP_PCM_BLOCK;++i) for(side=0;side<2;++side) {
            frame=(k*APP_PCM_BLOCK+i)*3/2%128;expected=0;
            for(c=0;c<4;++c) if((c==1 || c==2)==side)
                expected+=contribution(samples[(unsigned int)c*128+frame],voices[c].volume);
            assert(output[1+(unsigned int)side*APP_PCM_BLOCK+i]==(unsigned char)expected);
        }
    }
    /* Solo each voice: independent left/right isolation and signed extrema. */
    for(c=0;c<4;++c) for(volume=0;volume<2;++volume) {
        reset_voices();memset(samples,volume?127:128,sizeof samples);
        voices[c].active=1;voices[c].volume=64;voices[c].end=512;voices[c].step=256;
        assert(app_pcm_mix(voices,output,2,read_sample));
        side=(unsigned char)(c==1 || c==2);
        assert(output[side*2]==(volume?63:192) && output[side*2+1]==(volume?63:192));
        assert(!output[(1-side)*2] && !output[(1-side)*2+1]);
    }
    /* Exhaust the gain dispatch with every signed sample and public volume. */
    for(volume=0;volume<=64;++volume) {
        reset_voices();
        for(i=0;i<512;++i) samples[i]=(unsigned char)i;
        voices[0].active=1;voices[0].volume=volume;voices[0].end=512;voices[0].step=256;
        for(k=0;k<4;++k) {
            assert(app_pcm_mix(voices,output,64,read_sample));
            for(i=0;i<64;++i) {
                assert(output[i]==(unsigned char)contribution((unsigned char)(k*64+i),volume));
                assert(!output[64+i]);
            }
        }
    }
}
#ifdef MOD_STEREO_Z80_TEST
void system_main(void){run();mod_stereo_test_finished=1;mod_stereo_test_stop();}
#else
int main(void){run();puts("PASS: planar stereo panning, gain, loops, changing volumes and isolation");return 0;}
#endif
