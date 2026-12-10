#include "../../../src/apps/games/raycast/wall.h"
#include <string.h>
/* Frozen former renderer: eight independently filled panel bands. */
void rc_wall_reference(rc_wall* w) RC_WALL_CALL {
    uint8_t top=(144-w->height)/2,bottom=top+w->height,y=top,n,shade,band;
    memset(w->pixels,0x22,top);
    for(band=0;band<8;++band) {
        n=(uint8_t)(top+((unsigned int)w->height*(band+1))/8-y);
        if(!n) continue;
        shade=w->texture==0 || w->texture==8?w->color-1:w->color;
        memset(w->pixels+y,shade*17,n);
        if(n>2) w->pixels[y]=(w->color>4?w->color-2:w->color)*17;
        y+=n;
    }
    memset(w->pixels+bottom,0x33,144-bottom);
}
