#include "wall.h"
#include "columns.h"
#include <string.h>
#ifdef RC_WALL_PLANS
extern uint8_t rc_wall_plan;
#endif
static void fill(uint8_t* pixels,uint8_t row,uint8_t count,uint8_t ink) {
    uint8_t end=row+count;
    if(!rc_column_half) memset(pixels+row,ink,count);
    else for(row=(uint8_t)((row+1)&254);row<end;row+=2) pixels[row]=ink;
}
void rc_wall_build(rc_wall* w) RC_WALL_CALL {
    uint8_t top=(144-w->height)/2,y=top,gap=w->height>>3,remainder=w->height&7,error=0,n,band;
    uint8_t shade=(w->texture==0 || w->texture==8)?w->color-1:w->color;
    uint8_t seam=(w->color>4?w->color-2:w->color)*17;
    fill(w->pixels,0,top,0x22);fill(w->pixels,top,w->height,shade*17);
    fill(w->pixels,top+w->height,144-top-w->height,0x33);
#ifdef RC_WALL_PLANS
    /* Arithmetic reference for the optional portable renderer. */
    if(rc_wall_plan && w->height>=17) {
        uint8_t foot=top+w->height-1;
        if(!rc_column_half || !(foot&1)) w->pixels[foot]=0x11;
    }
#endif
    for(band=0;band<8;++band) {
        n=gap;error+=remainder;if(error>=8) {error-=8;++n;}
        if(n>2 && (!rc_column_half || !(y&1))) w->pixels[y]=seam;
        y+=n;
    }
}
