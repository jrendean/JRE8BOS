#include "app_psg_effect.h"
#include "app_vera_audio.h"

static void play(app_psg_effect* effect) {
    const app_psg_step* step=&effect->steps[effect->index];
    app_vera_psg_set(effect->channel,step->frequency,step->volume,
        step->waveform,step->route);
}
void app_psg_effect_init(app_psg_effect* effect) {
    effect->steps=0;
    effect->remaining=0;
    effect->channel=effect->count=effect->index=0;
}
void app_psg_effect_stop(app_psg_effect* effect) {
    if(effect->count) app_vera_psg_set(effect->channel,0,0,0,0);
    app_psg_effect_init(effect);
}
unsigned char app_psg_effect_start(app_psg_effect* effect,unsigned char channel,
    const app_psg_step* steps,unsigned char count) {
    unsigned char i;
    if(channel>=16 || !steps || !count) return 0;
    for(i=0;i<count;++i)
        if(!steps[i].duration || steps[i].volume>63 || (steps[i].route&0x3F)) return 0;
    app_psg_effect_stop(effect);
    effect->channel=channel; effect->steps=steps; effect->count=count;
    effect->remaining=steps[0].duration;
    play(effect);
    return 1;
}
unsigned char app_psg_effect_tick(app_psg_effect* effect,unsigned int elapsed) {
    unsigned char index=effect->index;
    while(effect->count && elapsed>=effect->remaining) {
        elapsed-=effect->remaining;
        if(++effect->index==effect->count) {
            app_psg_effect_stop(effect);
            return 0;
        }
        effect->remaining=effect->steps[effect->index].duration;
    }
    if(effect->count) {
        effect->remaining-=elapsed;
        if(effect->index!=index) play(effect);
    }
    return (unsigned char)(effect->count!=0);
}
