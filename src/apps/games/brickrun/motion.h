#ifndef BRICKRUN_MOTION_H
#define BRICKRUN_MOTION_H
/* Game policy atop the shared saturating axis helper: quarter-pixel targets,
 * sensitivity 1..4, and bounded catch-up. Keyboard/SNES stay independent. */
typedef struct { unsigned int target_q; } br_mouse_axis;
#define BR_MOUSE_STEP 8
void br_mouse_align(br_mouse_axis*,unsigned int position);
unsigned int br_mouse_step(br_mouse_axis*,unsigned int position,int delta,unsigned char sensitivity);
typedef struct { unsigned char direction,delay; } br_menu_repeat;
void br_menu_clear(br_menu_repeat*);
/* One menu step on press; delayed repeat for held navigation, zero on release. */
unsigned char br_menu_step(br_menu_repeat*,unsigned char direction);
#endif
