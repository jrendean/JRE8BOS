#include "audio.h"
#include "app_psg_effect.h"
static app_psg_effect weapon,feedback;
unsigned char rc_muted;
static const app_psg_step shot[2]={{3200,2,24,0xC0,0xC0},{700,3,12,0xC0,0xC0}};
static const app_psg_step hit[2]={{900,2,24,32,0xC0},{450,3,16,32,0xC0}};
/* A separate low falling triangle cue is never replaced by a simultaneous
 * weapon shot. Frame-clocked feedback also completes on a terminal screen. */
static const app_psg_step attacked[3]={{1220,2,28,0xC0,0xC0},{330,4,30,0x80,0xC0},{180,5,24,0x80,0xC0}};
static const app_psg_step pickup[2]={{1800,3,18,32,0xC0},{2700,4,18,32,0xC0}};
static const app_psg_step locked[1]={{400,5,16,0x40,0xC0}};
static const app_psg_step door[2]={{420,4,18,0xC0,0xC0},{260,4,10,0xC0,0xC0}};
void rc_audio_init(void) {app_psg_effect_init(&weapon);app_psg_effect_init(&feedback);rc_muted=0;}
void rc_audio_stop(void) {app_psg_effect_stop(&weapon);app_psg_effect_stop(&feedback);}
void rc_audio_tick(void) {app_psg_effect_tick(&weapon,1);app_psg_effect_tick(&feedback,1);}
void rc_audio_event(unsigned char event,unsigned char terminal) {
    if(terminal) app_psg_effect_stop(&weapon);
    if(rc_muted) return;
    if(!terminal && (event&1)) app_psg_effect_start(&weapon,0,event&2?hit:shot,2);
    if(event&4) app_psg_effect_start(&feedback,1,attacked,3);
    else if(event&(32|64|8)) app_psg_effect_start(&feedback,1,pickup,2);
    else if(event&128) app_psg_effect_start(&feedback,1,door,2);
    else if(event&16) app_psg_effect_start(&feedback,1,locked,1);
}
