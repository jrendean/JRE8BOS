#include "../../../src/apps/games/raycast/model.h"
/* Frozen pre-byte-cell traversal: keep this full-width oracle independent. */
uint8_t rc_visible_reference(const rc_player* p,int16_t x,int16_t y) {
    int16_t mx=p->x>>8,my=p->y>>8,tx=x>>8,ty=y>>8;
    int16_t dx=x-p->x,dy=y-p->y,stepx=1,stepy=1;
    uint16_t ax,ay;
    uint32_t sx,sy,ix,iy;
    uint8_t n;
    if(dx<0) {stepx=-1;dx=-dx;}if(dy<0) {stepy=-1;dy=-dy;}
    ax=(uint16_t)dx;ay=(uint16_t)dy;
    sx=(uint32_t)(stepx<0?(p->x&255):256-(p->x&255))*ay;
    sy=(uint32_t)(stepy<0?(p->y&255):256-(p->y&255))*ax;
    ix=(uint32_t)ay<<8;iy=(uint32_t)ax<<8;
    for(n=0;n<32;++n) {
        if(mx==tx && my==ty) return 1;
        if(mx!=tx && (my==ty || sx<sy)) {mx+=stepx;sx+=ix;}
        else {my+=stepy;sy+=iy;}
        if(mx<0 || my<0 || mx>=16 || my>=16 || rc_map[(uint16_t)my*16+mx]) return 0;
    }
    return 0;
}
