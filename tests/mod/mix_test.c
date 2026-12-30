#include "../../src/apps/utils/app_pcm_mix.h"
#include "../../src/apps/utils/app_pcm_mix_span.h"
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
static unsigned char samples[512],output[APP_PCM_BLOCK];
static volatile unsigned int read_calls;
#ifdef APP_PCM_SPAN_REFERENCE
static signed char span_levels[512];
static unsigned char span_expected[APP_PCM_BLOCK+2],span_actual[APP_PCM_BLOCK+2];
static app_pcm_mix_span_work span_result;
static const unsigned int phases[]={0,1,255,256,32767,65280U,65534U,65535U};
static const unsigned int steps[]={0,1,255,256,257,32767,32768U,65535U,4660};
static const unsigned char counts[]={1,2,31,64,128,APP_PCM_BLOCK};
#endif
#ifdef MOD_Z80_TEST
volatile unsigned int mod_test_failure;
volatile unsigned char mod_test_finished;
void mod_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_test_failure=__LINE__;mod_test_stop();}} while(0)
#endif
static unsigned char read_sample(unsigned long offset,unsigned char* dest,unsigned int count) {
    ++read_calls;assert(offset+count<=sizeof samples);memcpy(dest,samples+(unsigned int)offset,count);return 1;
}
#ifdef APP_PCM_SPAN_REFERENCE
static void span_parity(void) {
    unsigned int j;unsigned char p,s,c,m,a;
    for(j=0;j<512;++j) samples[j]=(unsigned char)(j*73+19);
    for(j=0;j<512;++j) span_levels[j]=(signed char)(unsigned char)(j^0xA5);
    for(a=0;a<2;++a) for(m=0;m<4;++m) for(p=0;p<8;++p) for(s=0;s<9;++s) for(c=0;c<6;++c) {
        for(j=0;j<sizeof span_actual;++j) span_actual[j]=span_expected[j]=(unsigned char)(j*61+7);
        app_pcm_mix_work.cache=(unsigned char*)(((unsigned int)samples+255)&0xFF00U)+a;app_pcm_mix_work.level=0;
        if(m==1 || m==3) app_pcm_mix_work.level=(signed char*)(((unsigned int)span_levels+255)&0xFF00U)+(m==1);
        app_pcm_mix_work.gain_shift=m==2?(s%6)+1:0;
#ifdef _Z80
        app_pcm_mix_work.bias=0;
#else
        app_pcm_mix_work.bias=64;
#endif
        app_pcm_mix_work.phase=phases[p];app_pcm_mix_work.step=steps[s];
        app_pcm_mix_work.remaining=counts[c];app_pcm_mix_work.wrapped=0;app_pcm_mix_work.output=span_expected+1;
        app_pcm_mix_span_reference();span_result=app_pcm_mix_work;
        app_pcm_mix_work.phase=phases[p];app_pcm_mix_work.step=steps[s];
        app_pcm_mix_work.remaining=counts[c];app_pcm_mix_work.wrapped=1;app_pcm_mix_work.output=span_actual+1;
        app_pcm_mix_span();
        assert(app_pcm_mix_work.phase==span_result.phase && app_pcm_mix_work.remaining==span_result.remaining);
        assert(app_pcm_mix_work.wrapped==span_result.wrapped);
        assert(app_pcm_mix_work.output-span_actual==span_result.output-span_expected);
        assert(!memcmp(span_actual,span_expected,sizeof span_actual));
    }
}
#endif
static void run(void) {
    unsigned int i,j;unsigned char c;int expected;
#ifdef APP_PCM_SPAN_REFERENCE
    span_parity();
#endif
    reset_voices();memset(samples,64,sizeof samples);
    for(c=0;c<4;++c) {
        voices[c].active=1;voices[c].volume=64;voices[c].end=512;
        voices[c].loop_length=512;voices[c].step=384;
    }
    for(i=0;i<256;++i) {
        assert(app_pcm_mix(voices,output,64,read_sample));
        for(c=0;c<64;++c) assert(output[c]==64);
    }
    assert(voices[0].phase==0);
    for(c=0;c<4;++c) voices[c].volume=0;
    assert(app_pcm_mix(voices,output,64,read_sample));
    for(c=0;c<64;++c) assert(!output[c]);
    assert(voices[0].phase==24576U);
    for(c=0;c<4;++c) voices[c].volume=64;
    assert(app_pcm_mix(voices,output,64,read_sample));
    for(c=0;c<64;++c) assert(output[c]==64);
    for(i=0;i<512;++i) samples[i]=(unsigned char)i;
    reset_voices();
    for(c=0;c<4;++c) {voices[c].active=1;voices[c].volume=64;voices[c].end=512;voices[c].loop_length=512;voices[c].step=384;}
    for(i=0;i<8;++i) {
        assert(app_pcm_mix(voices,output,64,read_sample));
        for(c=0;c<64;++c) {
            j=(i*64+c)*3/2;expected=(signed char)(unsigned char)j;
            expected=expected>=0?(expected/4)*4:-(((-expected+3)/4)*4);
            assert(output[c]==(unsigned char)expected);
        }
    }
    memset(samples,128,sizeof samples);reset_voices();
    for(c=0;c<4;++c) {voices[c].active=1;voices[c].volume=64;voices[c].end=2;voices[c].step=256;}
    assert(app_pcm_mix(voices,output,4,read_sample));
    assert(output[0]==128 && output[1]==128 && !output[2] && !output[3]);
    for(i=0;i<3;++i) assert(app_pcm_mix(voices,output,APP_PCM_BLOCK,read_sample));
    assert(!voices[0].active && !voices[3].active);
    assert(app_pcm_mix(voices,output,APP_PCM_BLOCK,read_sample));
    assert(!app_pcm_mix(voices,output,(unsigned char)(APP_PCM_BLOCK+1),read_sample));
    reset_voices();samples[0]=64;samples[1]=128;
    voices[0].active=1;voices[0].volume=64;voices[0].end=2;voices[0].loop_length=2;voices[0].step=256;
    read_calls=0;assert(app_pcm_mix(voices,output,APP_PCM_BLOCK,read_sample));
    assert(read_calls==1);
    for(i=0;i<APP_PCM_BLOCK;++i) assert(output[i]==(i&1?224:16));
    reset_voices();for(i=0;i<512;++i) samples[i]=(unsigned char)(i*8);
    voices[0].active=1;voices[0].volume=64;voices[0].end=10;voices[0].loop_start=2;voices[0].loop_length=4;voices[0].step=256;
    read_calls=0;
    for(i=0;i<4;++i) {
        assert(app_pcm_mix(voices,output,APP_PCM_BLOCK,read_sample));
        for(c=0;c<APP_PCM_BLOCK;++c) {j=i*APP_PCM_BLOCK+c;if(j>=10) j=2+(j-10)%4;assert(output[c]==j*2);}
    }
    assert(read_calls<=6); /* Reuse loops instead of fetching each repetition. */
    reset_voices();memset(samples,64,256);memset(samples+256,192,256);
    voices[0].active=1;voices[0].volume=64;voices[0].end=voices[0].loop_length=256;voices[0].step=256;
    read_calls=0;
    assert(app_pcm_mix(voices,output,128,read_sample) && output[0]==16);
    assert(app_pcm_mix(voices,output,128,read_sample) && read_calls==1);
    assert(app_pcm_mix(voices,output,128,read_sample) && read_calls==1 && output[0]==16);
    voices[0].cache_valid=0;
    voices[0].source=256;voices[0].position=voices[0].phase=0;
    assert(app_pcm_mix(voices,output,128,read_sample) && output[0]==240 && read_calls==2);
    reset_voices();voices[0].active=1;voices[0].cache=0;
    assert(!app_pcm_mix(voices,output,1,read_sample));
    /* Every volume and signed byte exercises both the shift and table paths.
     * Use explicit floor division as an oracle, independent of gain dispatch. */
    for(c=0;c<=64;++c) {
        reset_voices();
        for(i=0;i<512;++i) samples[i]=(unsigned char)i;
        voices[0].active=1;voices[0].volume=c;voices[0].end=512;voices[0].step=256;
        for(i=0;i<4;++i) {
            assert(app_pcm_mix(voices,output,64,read_sample));
            for(j=0;j<64;++j) {
                expected=i*64+j;if(expected>=128) expected-=256;
                expected*=((c+2)/4);
                expected=expected<0?-((-expected+63)/64):expected/64;
                assert(output[j]==(unsigned char)expected);
            }
        }
    }
    /* Short loops starting at cache offset zero only repeat across wraps
     * when their length divides the cache. Include a fractional Q8 step. */
    for(c=3;c<=8;++c) {
        reset_voices();
        for(i=0;i<8;++i) samples[i]=(unsigned char)(i*8);
        voices[0].active=1;voices[0].volume=64;voices[0].step=384;
        voices[0].end=voices[0].loop_length=c;
        read_calls=0;
        for(i=0;i<4;++i) {
            assert(app_pcm_mix(voices,output,APP_PCM_BLOCK,read_sample));
            for(j=0;j<APP_PCM_BLOCK;++j) {
                expected=(i*APP_PCM_BLOCK+j)*3/2;
                assert(output[j]==(expected%c)*2);
            }
        }
        if(c==4 || c==8) assert(read_calls==1);
        else assert(read_calls>1);
    }
    /* Odd short loops cover doubling, a partial final copy and the next refill. */
    for(c=3;c<=7;c+=2) {
        reset_voices();
        for(i=0;i<512;++i) samples[i]=(unsigned char)(i*8);
        voices[0].active=1;voices[0].volume=64;voices[0].end=10;
        voices[0].loop_start=2;voices[0].loop_length=c;voices[0].step=256;
        read_calls=0;
        for(i=0;i<12;++i) {
            assert(app_pcm_mix(voices,output,APP_PCM_BLOCK,read_sample));
            for(j=0;j<APP_PCM_BLOCK;++j) {
                expected=i*APP_PCM_BLOCK+j;
                if(expected>=10) expected=2+(expected-10)%c;
                assert(output[j]==expected*2);
            }
        }
    }
}
#ifdef MOD_Z80_TEST
void system_main(void){run();mod_test_finished=1;mod_test_stop();}
#else
int main(void){run();puts("PASS: four-voice signed PCM mix, volume, loop, end and bounds");return 0;}
#endif
