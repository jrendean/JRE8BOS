#include "app_pcm_mix.h"
#include "app_pcm_mix_span.h"
#include <string.h>
#include "app_pcm_gain_shape.h"
#ifdef APP_PCM_EXTERNAL_LEVELS
#ifdef _Z80
#define LEVEL_BYTES 256
#else
#define LEVEL_BYTES 128
#endif
#define GAIN_LEVEL(row) ((const signed char*)0x1100U+(unsigned int)(row)*LEVEL_BYTES)
#else
#include "app_pcm_gain_table.h"
#define GAIN_LEVEL(row) levels[row]
#endif
static unsigned char channel,selector;
static unsigned int filled,n,loop_at;
app_pcm_mix_span_work app_pcm_mix_work;
static app_pcm_voice* v;
static unsigned char (*reader)(unsigned long,unsigned char*,unsigned int);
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
    /* loop_at zero means a complete loop begins the cache. Only periods
     * dividing 256 can repeat forever on phase wrap. A partial final copy
     * must advance to its own offset on the next refill. */
    v->cache_valid=(!loop_at && !(v->loop_length & (v->loop_length-1)))?2:1;
    return 1;
}
unsigned char app_pcm_mix(app_pcm_voice* voices,unsigned char* output,
    unsigned char count,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char volume;
    if(!count || count>APP_PCM_BLOCK || !read) return 0;
    reader=read;memset(output,0,(unsigned int)count*APP_PCM_CHANNELS);
    for(channel=0,v=voices;channel<4;++channel,++v) {
        if(!v->active) continue;
        if(v->volume>64 || !v->cache) return 0;
        app_pcm_mix_work.cache=v->cache;
        volume=(v->volume+2)>>2;
        selector=shape[volume];app_pcm_mix_work.gain_shift=0;app_pcm_mix_work.level=0;
        if(volume) {
            if(selector&128) app_pcm_mix_work.gain_shift=(selector&127)-(APP_PCM_CHANNELS-1);
            else app_pcm_mix_work.level=GAIN_LEVEL(selector);
        }
#if LEVEL_BYTES == 128
        app_pcm_mix_work.bias=volume<<APP_PCM_CHANNELS;
#else
        app_pcm_mix_work.bias=0;
#endif
        app_pcm_mix_work.phase=v->phase;app_pcm_mix_work.step=v->step;
        if(!v->cache_valid && !refill()) return 0;
        app_pcm_mix_work.output=output;app_pcm_mix_work.remaining=count;
#if APP_PCM_CHANNELS == 2
        if(channel==1 || channel==2) app_pcm_mix_work.output+=count;
#endif
        do {
            app_pcm_mix_span();
            if(app_pcm_mix_work.wrapped && v->cache_valid!=2) {
                /* A final-frame wrap needs no data until the next call. The
                 * next tracker tick may retrigger this voice in the meantime. */
                v->cache_valid=0;
                if(app_pcm_mix_work.remaining && !refill()) return 0;
            }
        } while(app_pcm_mix_work.remaining);
        v->phase=app_pcm_mix_work.phase;
    }
    /* Mono: four -32..31 voices. Stereo: two -64..63 voices per side. */
    return 1;
}
