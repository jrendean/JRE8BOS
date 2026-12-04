#include "app_pcm_mix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static app_pcm_voice voices[4];
static unsigned char samples[512],output[64];
#ifdef MOD_Z80_TEST
volatile unsigned int mod_test_failure;
volatile unsigned char mod_test_finished;
void mod_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_test_failure=__LINE__;mod_test_stop();}} while(0)
#endif
static unsigned char read_sample(unsigned long offset,unsigned char* dest,unsigned int count) {
    assert(offset+count<=sizeof samples);memcpy(dest,samples+(unsigned int)offset,count);return 1;
}
static void run(void) {
    unsigned int i,j;unsigned char c;int expected;
    memset(samples,64,sizeof samples);
    for(c=0;c<4;++c) {
        voices[c].active=1;voices[c].volume=64;voices[c].end=512;
        voices[c].loop_length=512;voices[c].step=384;
    }
    for(i=0;i<256;++i) {
        assert(app_pcm_mix(voices,output,64,read_sample));
        for(c=0;c<64;++c) assert(output[c]==64);
    }
    assert(voices[0].phase==0);
    for(i=0;i<512;++i) samples[i]=(unsigned char)i;
    memset(voices,0,sizeof voices);
    for(c=0;c<4;++c) {voices[c].active=1;voices[c].volume=64;voices[c].end=512;voices[c].loop_length=512;voices[c].step=384;}
    for(i=0;i<8;++i) {
        assert(app_pcm_mix(voices,output,64,read_sample));
        for(c=0;c<64;++c) {
            j=(i*64+c)*3/2;expected=(signed char)(unsigned char)j;
            expected=expected>=0?(expected/4)*4:-(((-expected+3)/4)*4);
            assert(output[c]==(unsigned char)expected);
        }
    }
    memset(samples,128,sizeof samples);memset(voices,0,sizeof voices);
    for(c=0;c<4;++c) {voices[c].active=1;voices[c].volume=64;voices[c].end=2;voices[c].step=256;}
    assert(app_pcm_mix(voices,output,4,read_sample));
    assert(output[0]==128 && output[1]==128 && !output[2] && !output[3]);
    assert(!app_pcm_mix(voices,output,65,read_sample));
}
#ifdef MOD_Z80_TEST
void system_main(void){run();mod_test_finished=1;mod_test_stop();}
#else
int main(void){run();puts("PASS: four-voice signed PCM mix, volume, loop, end and bounds");return 0;}
#endif
