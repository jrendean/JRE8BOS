#ifndef RC_CONTROL_H
#define RC_CONTROL_H
#include "app_input.h"
#include <stdint.h>
typedef struct {int8_t forward,strafe,turn;uint8_t fire,use,speed;} rc_command;
extern app_input_state_t rc_input;
extern unsigned char rc_done,rc_lost,rc_menu_actions,rc_walk_speed,rc_turn_speed,rc_timing_active;
/* Keyboard, controller and menu all feed the same one-shot flags. */
#define RC_RESTART 2
#define RC_TOGGLE_HELP 64
#define RC_MENU_QUIT 255
extern unsigned char rc_extra;
extern unsigned int rc_video_frames,rc_dropped_steps;
void rc_begin_frame(void);
void rc_controls_init(void);
void rc_clock(void);
void rc_poll(void);
void rc_timing_reset(void);
void rc_timing_discard(void);
unsigned char rc_command_next(rc_command* command);
/* Bounded wait. Nonzero means a video event occurred, or the optional ready-
 * command path can resume existing model work. Only rc_clock counts video. */
unsigned char rc_wait_video(void);
void rc_audio_tick(void);
#endif
