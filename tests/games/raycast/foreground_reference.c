#include "../../../src/apps/games/raycast/foreground.h"
#include "../../../src/apps/games/raycast/model.h"
#include <string.h>
/* Frozen former foreground raster. Derive its geometry from height, ignoring
 * the new precomputed head/body/chest/feet fields in the shared test record. */
static void paint(uint8_t* pixels,uint8_t y,uint8_t n,uint8_t ink) {memset(pixels+y,ink,n);}
void rc_foreground_reference(rc_foreground_work* f) RC_FOREGROUND_CALL {
    uint8_t i,relative,col=f->column,top,eye,body,height,radius;
    const rc_billboard* p;
    for(i=0;i<f->count;++i) {
        p=&f->actors[f->order[i]];
        if(!p->height || col<p->left || col>p->right || p->depth>=f->depth) continue;
        height=p->height;top=p->top;eye=top+height/4;body=top+height/3;radius=height/12+1;
        relative=(uint8_t)(col<p->center?p->center-col:col-p->center);
        if(p->kind==RC_MEDKIT) {
            paint(f->pixels,top,height,0xCC);
            if(!relative) paint(f->pixels,top,height,0xFF);
            else paint(f->pixels,top+height/3,height/3,0xFF);
        } else if(p->kind==RC_KEY) {
            if(relative<radius) paint(f->pixels,top,height/3,0xEE);
            if(col>p->center) paint(f->pixels,body,height/4,0xEE);
            if(!relative) paint(f->pixels,top,height,0xEE);
        } else if(relative<radius) {
            paint(f->pixels,top,height/4,0xCC);
            paint(f->pixels,eye,body-eye,relative?0xFF:0xCC);
            paint(f->pixels,body,(height*5)/12,p->ink);
            if(relative) paint(f->pixels,top+(height*3)/4,height/4,0xDD);
        } else paint(f->pixels,body,height/3,p->ink);
    }
    if(col>=35 && col<=44) paint(f->pixels,126,18,col==35||col==44?0x44:0x55);
    if(col>=38 && col<=41) paint(f->pixels,114,30,col==38||col==41?0x66:0x44);
    if(f->flash && col>=37 && col<=42) paint(f->pixels,103,11,(col&1)?0xBB:0xFF);
    if(col==39) paint(f->pixels,70,5,0xFF);
    if(col==40) paint(f->pixels,72,1,0xFF);
}
