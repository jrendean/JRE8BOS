#include "control.h"
#include "app_control.h"
#include "app_platform_vera.h"
#include <string.h>
app_input_state_t rc_input;
unsigned char rc_done,rc_lost,rc_menu_actions,rc_walk_speed,rc_turn_speed,rc_timing_active;
unsigned char rc_extra;
unsigned int rc_video_frames,rc_dropped_steps;
static rc_command commands[8];
static unsigned char head,tail,count,phase,fire_request,use_request;
static int8_t strafe_request;
/* Decode the SDK reports at fixed addresses. Only player one drives
 * the game, and direction edges are already present in commands. */
#define HELD(code,ext) (rc_input.keys[((code)>>3)+32*(ext)] & (1<<((code)&7)))
void rc_begin_frame(void) {
    rc_input.commands=rc_input.buttons_pressed=rc_input.input_lost=0;
    rc_input.character=rc_input.navigation=rc_input.buttons_released=0;
    memset(rc_input.pressed,0,sizeof rc_input.pressed);
    memset(rc_input.released,0,sizeof rc_input.released);
    rc_input.mouse_x=rc_input.mouse_y=rc_input.wheel=0;
}
static unsigned char game_actions(void) {
    unsigned char a=rc_input.commands;
    if(HELD(0x1c,0) || HELD(0x6b,1) || (rc_input.snes[0]&APP_SNES_LEFT)) a|=APP_ACTION_LEFT;
    if(HELD(0x23,0) || HELD(0x74,1) || (rc_input.snes[0]&APP_SNES_RIGHT)) a|=APP_ACTION_RIGHT;
    if(HELD(0x1d,0) || HELD(0x75,1) || (rc_input.snes[0]&APP_SNES_UP)) a|=APP_ACTION_UP;
    if(HELD(0x1b,0) || HELD(0x72,1) || (rc_input.snes[0]&APP_SNES_DOWN)) a|=APP_ACTION_DOWN;
    if((rc_input.pressed[0]&(APP_SNES_A|APP_SNES_B)) || (rc_input.buttons_pressed&1)) a|=APP_ACTION_CONFIRM;
    if(rc_input.pressed[0]&APP_SNES_START) a|=APP_ACTION_PAUSE;
    if(rc_input.pressed[0]&APP_SNES_SELECT) a|=APP_ACTION_QUIT;
    return a;
}
static os_input_event_t report;
#define INPUT_STATE (&rc_input)
#define INPUT_EVENT (&report)
#define INPUT_RESET() memset(&rc_input,0,sizeof rc_input)
#include "app_input_decode.inc"
void rc_timing_discard(void) {head=tail=count=phase=0;}
void rc_timing_reset(void) {rc_timing_discard();fire_request=use_request=0;strafe_request=0;rc_begin_frame();}
void rc_controls_init(void) {
    rc_done=rc_lost=rc_menu_actions=rc_timing_active=0;rc_extra=rc_video_frames=rc_dropped_steps=0;rc_walk_speed=rc_turn_speed=1;
    memset(&rc_input,0,sizeof rc_input);rc_timing_reset();
}
static void sample(void) {
    unsigned char actions=game_actions(),left,right;
    rc_command* c=&commands[head];
    if(count<8) {
        c->forward=(actions&APP_ACTION_UP)?((actions&APP_ACTION_DOWN)?0:1):((actions&APP_ACTION_DOWN)?-1:0);
        c->turn=(actions&APP_ACTION_LEFT)?((actions&APP_ACTION_RIGHT)?0:-(int8_t)rc_turn_speed):((actions&APP_ACTION_RIGHT)?(int8_t)rc_turn_speed:0);
        left=(unsigned char)(strafe_request<0 || HELD(0x1A,0) || (rc_input.snes[0]&APP_SNES_L));
        right=(unsigned char)(strafe_request>0 || HELD(0x22,0) || (rc_input.snes[0]&APP_SNES_R));
        c->strafe=left?(right?0:-1):(right?1:0);
        c->fire=(unsigned char)(fire_request || HELD(0x29,0) || (rc_input.snes[0]&(APP_SNES_A|APP_SNES_B)) || ((rc_input.buttons|rc_input.buttons_pressed)&1));
        c->use=(unsigned char)(use_request || (rc_input.pressed[0]&APP_SNES_X));c->speed=rc_walk_speed;head=(unsigned char)((head+1)&7);++count;
    } else ++rc_dropped_steps;
    fire_request=use_request=0;strafe_request=0;rc_begin_frame();
}
void rc_clock(void) {
#ifdef RC_CLOCK_RAW
    if(!(app_platform_vera_read_irq()&1)) return;
    app_platform_vera_write_irq(1);
#else
    if(!(app_platform_vera_read_reg(7)&1)) return;
    app_platform_vera_write_reg(7,1);
#endif
    ++rc_video_frames;
#ifndef RC_BENCH2
    rc_audio_tick();
#endif
    if(rc_timing_active) {if(++phase==6) {phase=0;sample();}} else phase=0;
}
void rc_poll(void) {
    unsigned char c;
    if(!app_input_poll(&report)) return;
    if(app_control_event_is_abort(&report)) {rc_done=1;return;}
    decode_input();
#ifdef RC_INPUT_FILTER
    /* Mouse deltas never trigger a gameplay command. */
    if(report.device!=INPUT_ADAPTER_DEV_MOUSE || report.type==INPUT_ADAPTER_MSG_MOUSE_BTN)
#endif
    rc_menu_actions|=game_actions()&(APP_ACTION_CONFIRM|APP_ACTION_PAUSE|APP_ACTION_QUIT);
    if(rc_input.pressed[0]&APP_SNES_Y) rc_extra|=RC_TOGGLE_HELP;
    if(rc_input.input_lost) rc_lost=1;
    if(report.device || report.type!=INPUT_ADAPTER_MSG_KEY_CHAR) return;
    c=report.value_lo;if(c>='A' && c<='Z') c+='a'-'A';
    if(c=='m') rc_extra|=1;
    if(c=='r') rc_extra|=RC_RESTART;
    if(c=='t') rc_extra|=4;
    if(c=='[') rc_extra|=8;
    if(c==']') rc_extra|=16;
    if(c=='v') rc_extra|=32;
    if(c=='h') rc_extra|=RC_TOGGLE_HELP;
    if(c=='k') rc_extra|=128;
    if(c=='e' || c==13) use_request=1;
    if(c==' ') fire_request=1;
    if(c=='z') strafe_request=-1;
    if(c=='x') strafe_request=1;
}
unsigned char rc_command_next(rc_command* c) {
    if(!count) return 0;*c=commands[tail];tail=(unsigned char)((tail+1)&7);--count;
#ifdef RC_LATE_ACTIONS
    /* A tap polled during a long render can use the next queued model step.
     * Movement stays FIFO and no extra simulation step is manufactured. If
     * the queue is empty, sample() retains ownership of the pending edges. */
    if(fire_request) c->fire=1;if(use_request) c->use=1;
    fire_request=use_request=0;
#endif
    return 1;
}
unsigned char rc_wait_video(void) {
    unsigned int n,old=rc_video_frames;
#ifdef RC_READY_COMMANDS
    /* Rendering already polls the video clock and may leave sampled commands.
     * Return to the bounded consumer instead of waiting for another VSYNC.
     * Paused/title/terminal states do not take this path or generate work. */
    if(rc_timing_active && count) return 1;
#endif
    for(n=0;n<4096 && !rc_done;++n) {
        rc_clock();if(n<4) rc_poll();
        if(rc_video_frames!=old) return 1;
    }
    return 0;
}
