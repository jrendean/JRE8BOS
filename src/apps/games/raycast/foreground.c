#include "foreground.h"
#include "model.h"
#include "columns.h"
#include <string.h>
static void paint(uint8_t* pixels,uint8_t row,uint8_t count,uint8_t ink) {
    uint8_t end=row+count;
#ifdef RC_WALL_CACHE
    if(count) rc_foreground_written=1;
#endif
    if(!rc_column_half) memset(pixels+row,ink,count);
    else for(row=(uint8_t)((row+1)&254);row<end;row+=2) pixels[row]=ink;
}
void rc_foreground_build(rc_foreground_work* f) RC_FOREGROUND_CALL {
    uint8_t i,relative,radius,body,eye,col=f->column;
    const rc_billboard* p;
#ifdef RC_WALL_CACHE
    rc_foreground_written=0;
#endif
    for(i=0;i<f->count;++i) {
        p=&f->actors[f->order[i]];
        if(col<p->left || col>p->right || p->depth>=f->depth) continue;
        relative=(uint8_t)(col<p->center?p->center-col:col-p->center);
        radius=(p->body>>2)+1;body=p->top+p->body;eye=p->top+p->head;
        if(p->kind==RC_MEDKIT) {
            paint(f->pixels,p->top,p->height,0xCC);
            if(!relative) paint(f->pixels,p->top,p->height,0xFF);
            else paint(f->pixels,body,p->body,0xFF);
        } else if(p->kind==RC_KEY) {
            if(relative<radius) paint(f->pixels,p->top,p->body,0xEE);
            if(col>p->center) paint(f->pixels,body,p->head,0xEE);
            if(!relative) paint(f->pixels,p->top,p->height,0xEE);
        } else if(relative<radius) {
            paint(f->pixels,p->top,p->head,0xCC);
            paint(f->pixels,eye,p->body-p->head,relative?0xFF:0xCC);
            paint(f->pixels,body,p->chest,p->ink);
            if(relative) paint(f->pixels,p->feet,p->head,0xDD);
        } else paint(f->pixels,body,p->body,p->ink);
    }
    if(col>=35 && col<=44) paint(f->pixels,126,18,col==35||col==44?0x44:0x55);
    if(col>=38 && col<=41) paint(f->pixels,114,30,col==38||col==41?0x66:0x44);
    if(f->flash && col>=37 && col<=42) paint(f->pixels,103,11,(col&1)?0xBB:0xFF);
    if(col==39) paint(f->pixels,70,5,0xFF);
    if(col==40) paint(f->pixels,72,1,0xFF);
}
