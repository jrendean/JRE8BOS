#include "app_pcm_mix.h"
#include "app_pcm_mix_span.h"
#include <string.h>
/* One audio producer, nonreentrant. Initialized DATA keeps the lookup maps out
 * of the native Z80's small high-BSS area. Volume is quantized to 17 levels. */
static signed char levels[16][256]={{1}}; /* Silent level needs no 256-byte map. */
static unsigned char initialized,channel;
static unsigned int filled,n,loop_at;
app_pcm_mix_span_work app_pcm_mix_work;
static app_pcm_voice* v;
static unsigned char (*reader)(unsigned long,unsigned char*,unsigned int);
static void initialize(void) {
    unsigned int x;unsigned char volume;
    for(volume=1;volume<=16;++volume) for(x=0;x<256;++x)
        levels[volume-1][x]=(signed char)(((int)(signed char)(unsigned char)x*volume)>>(7-APP_PCM_CHANNELS));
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
        if(loop_at<APP_PCM_CACHE && v->position==v->loop_start)
            memcpy(app_pcm_mix_work.cache+filled,app_pcm_mix_work.cache+loop_at,n);
        else {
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
        app_pcm_mix_work.level=volume?levels[volume-1]:0;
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
