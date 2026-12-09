#include "wall.h"
#include <string.h>
void rc_wall_build(rc_wall* w) RC_WALL_CALL {
    uint8_t top=(144-w->height)/2,y=top,gap=w->height>>3,remainder=w->height&7,error=0,n,band;
    uint8_t shade=(w->texture==0 || w->texture==8)?w->color-1:w->color;
    uint8_t seam=(w->color>4?w->color-2:w->color)*17;
    memset(w->pixels,0x22,top);memset(w->pixels+top,shade*17,w->height);
    memset(w->pixels+top+w->height,0x33,144-top-w->height);
    for(band=0;band<8;++band) {
        n=gap;error+=remainder;if(error>=8) {error-=8;++n;}
        if(n>2) w->pixels[y]=seam;
        y+=n;
    }
}
