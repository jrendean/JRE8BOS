#include "motion.h"
#include "app_input.h"
void br_menu_clear(br_menu_repeat* repeat) { repeat->direction=repeat->delay=0; }
unsigned char br_menu_step(br_menu_repeat* repeat,unsigned char direction) {
    if(!direction) { br_menu_clear(repeat);return 0; }
    if(direction!=repeat->direction) { repeat->direction=direction;repeat->delay=15;return direction; }
    if(repeat->delay) { --repeat->delay;return 0; }
    repeat->delay=4;return direction;
}
void br_mouse_align(br_mouse_axis* axis,unsigned int position) {
    axis->target_q=(position>256?256:position)*4;
}
unsigned int br_mouse_step(br_mouse_axis* axis,unsigned int position,int delta,unsigned char sensitivity) {
    unsigned char i; int distance;
    if(sensitivity<1 || sensitivity>4) sensitivity=1;
    for(i=0;i<sensitivity;++i) axis->target_q=app_input_move_axis(axis->target_q,delta,1024);
    distance=(int)((axis->target_q+2)/4)-(int)position;
    if(distance>BR_MOUSE_STEP) distance=BR_MOUSE_STEP;
    if(distance< -BR_MOUSE_STEP) distance=-BR_MOUSE_STEP;
    return app_input_move_axis(position,distance,256);
}
