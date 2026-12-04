#include "app_pcm_mix.h"
#include <string.h>
/* One audio producer, nonreentrant. Initialized DATA keeps the lookup maps out
 * of the native Z80's small high-BSS area. Volume is quantized to 17 levels. */
static signed char levels[17][256]={{1}};
static unsigned char initialized,channel,i;
static unsigned int phase,before,filled,n;
static unsigned char* cache;
static signed char* level;
static unsigned char sum[APP_PCM_BLOCK];
static app_pcm_voice* v;
static unsigned char (*reader)(unsigned long,unsigned char*,unsigned int);
static void initialize(void) {
    unsigned int x;unsigned char volume;
    for(volume=0;volume<=16;++volume) for(x=0;x<256;++x)
        levels[volume][x]=(signed char)(((int)(signed char)(unsigned char)x*volume)>>6);
    initialized=1;
}
static unsigned char refill(void) {
    filled=0;
    while(filled<APP_PCM_CACHE) {
        if(v->position==v->end) {
            if(v->loop_length>=2) {v->position=v->loop_start;v->end=v->loop_start+v->loop_length;}
            else {memset(cache+filled,0,APP_PCM_CACHE-filled);break;}
        }
        if(v->position>v->end) return 0;
        n=v->end-v->position;
        if(n>APP_PCM_CACHE-filled) n=APP_PCM_CACHE-filled;
        if(!reader(v->source+v->position,cache+filled,n)) return 0;
        v->position+=n;filled+=n;
    }
    v->cache_count=APP_PCM_CACHE;return 1;
}
unsigned char app_pcm_mix(app_pcm_voice* voices,unsigned char* output,
    unsigned char count,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned int step;
    if(!count || count>APP_PCM_BLOCK || !read) return 0;
    reader=read;if(!initialized) initialize();memset(sum,0,count);
    for(channel=0;channel<4;++channel) {
        v=&voices[channel];if(!v->active) continue;
        if(v->volume>64) return 0;
        cache=v->cache;level=levels[(v->volume+2)>>2];phase=v->phase;step=v->step;
        if(!v->cache_count && !refill()) return 0;
        for(i=0;i<count;++i) {
            sum[i]+=level[cache[phase>>8]];
            before=phase;phase+=step;
            if(phase<before && !refill()) return 0;
        }
        v->phase=phase;
    }
    /* Each contribution is -32..31; the four-voice sum fits signed 8-bit. */
    memcpy(output,sum,count);return 1;
}
