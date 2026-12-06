/* Effect behavior reference: ProTracker replayer, 8bitbubsy/pt2-clone.
 * https://github.com/8bitbubsy/pt2-clone/blob/master/src/pt2_replayer.c
 * Local bounded semantics/deviations and tests are documented in docs/audio/MODPLAY.md;
 * this reference is not a claim of full ProTracker compatibility. */
#include "app_mod.h"
#ifdef __CC65__
#pragma register-vars(push,on)
#endif
/* Half-cycle sine magnitudes, floor(255*sin(pi*n/32)), not PCM wave data. */
static const unsigned char sine[32]={0,24,49,74,97,120,141,161,180,197,212,224,235,244,250,253,
    255,253,250,244,235,224,212,197,180,161,141,120,97,74,49,24};
static void volume(register app_pcm_voice* v,unsigned char up,unsigned char down) {
    unsigned int n;
    if(up) {n=v->volume+up;v->volume=n>64?64:(unsigned char)n;}
    else v->volume=v->volume>down?v->volume-down:0;
}
unsigned int app_mod_fx_tick(register app_mod_song* s,unsigned char c) {
    register app_mod_channel* f=&s->channel[c];
    unsigned char e=f->effect,p=f->parameter;
    unsigned int period,delta;
    register app_pcm_voice* v;
    if(e==14) {
        if(!s->tick) {
            v=&s->voice[c];
            if((p>>4)==10) volume(v,p&15,0);
            if((p>>4)==11) volume(v,0,p&15);
        }
        return 0;
    }
    if(!s->tick && !s->delayed) return 0;
    if(e==10) {volume(&s->voice[c],p>>4,p&15);return 0;}
    period=f->period;
    if(!period) return 0;
    if(e==1 && p) period=period>p+28?period-p:28;
    else if(e==2 && p) {period+=p;if(period>4095) period=4095;}
    else if(e==3) {
        if(!f->target || !f->slide) return 0;
        if(period<f->target) {
            period+=f->slide;if(period>=f->target) period=f->target;
        } else period=period-f->target>f->slide?period-f->slide:f->target;
        if(period==f->target) f->target=0;
    } else if(e==4) {
        delta=((unsigned int)sine[(f->phase>>2)&31]*(f->vibrato&15))>>7;
        period=f->phase&128?(period>delta?period-delta:1):period+delta;
        f->phase+=(f->vibrato>>4)*4;
        return period;
    } else return 0;
    f->period=period;return period;
}

#ifdef __CC65__
#pragma register-vars(pop)
#endif
