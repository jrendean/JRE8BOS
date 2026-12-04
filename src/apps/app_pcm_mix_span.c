#include "app_pcm_mix_span.h"
#ifdef __CC65__
#pragma register-vars(push,on)
#endif
#ifdef APP_PCM_SPAN_REFERENCE
void app_pcm_mix_span_reference(void) {
#else
void app_pcm_mix_span(void) {
#endif
    register unsigned int phase=app_pcm_mix_work.phase,step=app_pcm_mix_work.step;
    register unsigned char* destination=app_pcm_mix_work.output;
    unsigned char left=app_pcm_mix_work.remaining,sample;unsigned int before;
    app_pcm_mix_work.wrapped=0;
    do {
        if(app_pcm_mix_work.gain_shift) {
            *destination+=((int)(signed char)app_pcm_mix_work.cache[phase>>8])>>app_pcm_mix_work.gain_shift;
        } else if(app_pcm_mix_work.level) {
            sample=app_pcm_mix_work.cache[phase>>8];
            *destination+=app_pcm_mix_work.level[app_pcm_mix_work.bias?sample&127:sample]-(sample&128?app_pcm_mix_work.bias:0);
        }
        ++destination;before=phase;phase+=step;--left;
        if(phase<before) {app_pcm_mix_work.wrapped=1;break;}
    } while(left);
    app_pcm_mix_work.phase=phase;app_pcm_mix_work.output=destination;app_pcm_mix_work.remaining=left;
}
#ifdef __CC65__
#pragma register-vars(pop)
#endif
