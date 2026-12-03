#ifndef BRICKRUN_RENDER_H
#define BRICKRUN_RENDER_H
#include "model.h"
#define BR_TITLE 0
#define BR_HELP 1
#define BR_GAME 2
#define BR_PAUSE 3
#define BR_QUIT 4
#define BR_OVER 5
#define BR_VICTORY 6
unsigned char br_view_begin(unsigned char (*checkpoint)(void));
void br_view_end(void);
void br_view_menu(unsigned char scene,unsigned char selection,unsigned int best,unsigned char muted);
void br_view_board(const br_model*,unsigned char muted);
void br_view_update(const br_model*,unsigned char muted);
void br_view_menu_select(unsigned char old_selection,unsigned char selection);
void br_view_mute(unsigned char scene,unsigned char muted);
void br_view_sensitivity(unsigned char value);
void br_view_pointer(unsigned int x,unsigned int y,unsigned char show);
#endif
