#include "app_pcm_mix.h"
#include "app_pcm_mix_span.h"
#include <string.h>
/* One audio producer, nonreentrant. Initialized DATA keeps the lookup maps out
 * of the native Z80's small high-BSS area. Volume is quantized to 17 levels. */
/* Negative x is (x&127)-128. The 128*gain correction is integral, so this
 * half-table preserves every signed sample exactly, including -128. */
/* Power-of-two gains use exact arithmetic shifts instead of stored rows. */
static const unsigned char shape[17]={0,134,133,0,132,1,2,3,131,4,5,6,7,8,9,10,130};
#ifdef _Z80
/* Z80 has room for complete signed maps: avoid a sign correction per sample. */
#define LEVEL_BYTES 256
#else
#define LEVEL_BYTES 128
#endif
static signed char levels[11][LEVEL_BYTES]={{1}};
static unsigned char initialized,channel,selector;
static unsigned int filled,n,loop_at;
app_pcm_mix_span_work app_pcm_mix_work;
static app_pcm_voice* v;
static unsigned char (*reader)(unsigned long,unsigned char*,unsigned int);
static void initialize(void) {
    unsigned int x;unsigned char volume;
    for(volume=1;volume<=16;++volume) {
        selector=shape[volume];if(selector&128) continue;
        for(x=0;x<LEVEL_BYTES;++x) levels[selector][x]=(signed char)(((int)(signed char)x*volume)>>(7-APP_PCM_CHANNELS));
    }
    initialized=1;
}
static unsigned char refill(void) {
    filled=0;loop_at=APP_PCM_CACHE;
    while(filled<APP_PCM_CACHE) {
        if(v->position==v->end) {
            if(v->loop_length>=2) {v->position=v->loop_start;v->end=v->loop_start+v->loop_length;}
            else {if(!filled) v->active=0;memset(app_pcm_mix_work.cache+filled,0,APP_PCM_CACHE-filled);break;}
        }
        if(v->position>v->end) return 0;
        n=v->end-v->position;
        if(n>APP_PCM_CACHE-filled) n=APP_PCM_CACHE-filled;
        if(loop_at<APP_PCM_CACHE && v->position==v->loop_start) {
            /* Repeat an already complete loop by doubling the cached span.
             * Copies never overlap. Only the final partial copy needs modulo;
             * a three-byte loop must not require 85 C iterations per refill. */
            n=filled-loop_at;
            if(n>APP_PCM_CACHE-filled) {
                n=APP_PCM_CACHE-filled;v->position+=n%v->loop_length;
            }
            memcpy(app_pcm_mix_work.cache+filled,app_pcm_mix_work.cache+loop_at,n);
            filled+=n;continue;
        } else {
            if(!reader(v->source+v->position,app_pcm_mix_work.cache+filled,n)) return 0;
            if(v->position==v->loop_start && n==v->loop_length) loop_at=filled;
        }
        v->position+=n;filled+=n;
    }
    v->cache_count=APP_PCM_CACHE;return 1;
}
unsigned char app_pcm_mix(app_pcm_voice* voices,unsigned char* output,
    unsigned char count,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char volume;
    if(!count || count>APP_PCM_BLOCK || !read) return 0;
    reader=read;if(!initialized) initialize();memset(output,0,(unsigned int)count*APP_PCM_CHANNELS);
    for(channel=0;channel<4;++channel) {
        v=&voices[channel];if(!v->active) continue;
        if(v->volume>64) return 0;
        app_pcm_mix_work.cache=v->cache;
        volume=(v->volume+2)>>2;
        selector=shape[volume];app_pcm_mix_work.gain_shift=0;app_pcm_mix_work.level=0;
        if(volume) {
            if(selector&128) app_pcm_mix_work.gain_shift=(selector&127)-(APP_PCM_CHANNELS-1);
            else app_pcm_mix_work.level=levels[selector];
        }
        app_pcm_mix_work.bias=LEVEL_BYTES==128?volume<<APP_PCM_CHANNELS:0;
        app_pcm_mix_work.phase=v->phase;app_pcm_mix_work.step=v->step;
        if(!v->cache_count && !refill()) return 0;
        app_pcm_mix_work.output=output;app_pcm_mix_work.remaining=count;
#if APP_PCM_CHANNELS == 2
        if(channel==1 || channel==2) app_pcm_mix_work.output+=count;
#endif
        do {
            app_pcm_mix_span();
            if(app_pcm_mix_work.wrapped && !refill()) return 0;
        } while(app_pcm_mix_work.remaining);
        v->phase=app_pcm_mix_work.phase;
    }
    /* Mono: four -32..31 voices. Stereo: two -64..63 voices per side. */
    return 1;
}
