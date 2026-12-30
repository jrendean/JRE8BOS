#include "app_mod.h"
/* Before the first tracker tick the voice caches are unused. Borrow 128 bytes
 * from voice zero rather than keeping a separate preparation buffer alive
 * during playback. Native song/cache placement also makes these transfers flat. */
unsigned char app_mod_prepare(app_mod_song* s,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int),
    unsigned char (*write)(unsigned long,const unsigned char*,unsigned int),
    unsigned char (*cancel)(void)) {
#if APP_MOD_PREPARE_SHIFT == 0
    /* Full-detail profiling uses the original sample offsets and pitch. */
    (void)write;
    return !s->sample_shift && read && (!cancel || !cancel());
#else
    unsigned char c,i,j,n;unsigned int at,limit,loop_end;int value;
    unsigned long target=s->sample[0].source;
    unsigned char* scratch=s->voice[0].cache;
    app_mod_sample* sample;
    if(s->sample_shift || !read || !write) return 0;
    for(c=0;c<31;++c) {
        sample=&s->sample[c];limit=sample->length&~((1<<APP_MOD_PREPARE_SHIFT)-1);at=0;
        while(at<limit) {
            if(cancel && cancel()) return 0;
            n=limit-at>128?128:(unsigned char)(limit-at);
            if(!read((unsigned long)sample->source+at,scratch,n)) return 0;
            for(i=0,j=0;j<n;++i,j+=(1<<APP_MOD_PREPARE_SHIFT)) {
                value=(int)(signed char)scratch[j]+(signed char)scratch[j+1];
#if APP_MOD_PREPARE_SHIFT == 2
                value+=(int)(signed char)scratch[j+2]+(signed char)scratch[j+3];
#endif
                scratch[i]=(unsigned char)(value/(1<<APP_MOD_PREPARE_SHIFT));
            }
            if(!write(target+(at>>APP_MOD_PREPARE_SHIFT),scratch,n>>APP_MOD_PREPARE_SHIFT)) return 0;
            at+=n;
        }
        loop_end=(sample->loop_start+sample->loop_length)>>APP_MOD_PREPARE_SHIFT;
        sample->length=limit>>APP_MOD_PREPARE_SHIFT;sample->loop_start>>=APP_MOD_PREPARE_SHIFT;
        sample->source=target;target+=sample->length;
        sample->tuned_factor>>=APP_MOD_PREPARE_SHIFT;
        sample->loop_length=loop_end-sample->loop_start;
        if(sample->loop_length<2) sample->loop_start=sample->loop_length=0;
    }
    s->sample_shift=APP_MOD_PREPARE_SHIFT;s->pitch_factor>>=APP_MOD_PREPARE_SHIFT;return 1;
#endif
}
