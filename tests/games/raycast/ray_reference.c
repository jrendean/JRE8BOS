/* Frozen pre-optimization Q8 oracle; keep independent of optimized kernels. */
#include "../../../src/apps/games/raycast/model.h"
static const int16_t rc_sine[64]={
 0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,
 256,255,251,245,237,226,213,198,181,162,142,121,98,74,50,25,
 0,-25,-50,-74,-98,-121,-142,-162,-181,-198,-213,-226,-237,-245,-251,-255,
 -256,-255,-251,-245,-237,-226,-213,-198,-181,-162,-142,-121,-98,-74,-50,-25
};
void rc_cast_reference(const rc_player* p,int16_t dx,int16_t dy,rc_hit* h) {
    uint16_t ax,ay,tx,ty,sx,sy,t=256;
    int16_t mx=p->x>>8,my=p->y>>8,stepx=1,stepy=1;
    uint8_t i,side=0,material=1;
    int32_t coordinate;
    if(!dx && !dy) {h->distance=32767;h->side=h->texture=0;h->material=1;return;}
    ax=(uint16_t)(dx<0?-dx:dx);ay=(uint16_t)(dy<0?-dy:dy);
    /* Saturation gives axis-parallel rays infinity without division by zero.
     * Bound to 32767 so side additions cannot wrap before the map exit. */
    tx=ax>2?(uint16_t)(65535u/ax):32767;
    ty=ay>2?(uint16_t)(65535u/ay):32767;
    if(dx<0) {stepx=-1;sx=(uint16_t)(p->x&255);} else sx=256-(p->x&255);
    if(dy<0) {stepy=-1;sy=(uint16_t)(p->y&255);} else sy=256-(p->y&255);
    sx=ax?(uint16_t)(((uint32_t)sx*tx)>>8):32767;
    sy=ay?(uint16_t)(((uint32_t)sy*ty)>>8):32767;
    for(i=0;i<32;++i) {
        if(sx<sy) {t=sx;sx+=tx;mx+=stepx;side=0;}
        else {t=sy;sy+=ty;my+=stepy;side=1;}
        if(mx<0 || mx>=16 || my<0 || my>=16) {material=1;break;}
        material=rc_map[(uint16_t)my*16+(uint16_t)mx];
        if(material) break;
    }
    h->distance=t<16?16:t;h->side=side;h->material=material;
    coordinate=(side?p->x:p->y)+rc_q8((int32_t)t*(side?dx:dy));
    h->texture=(uint8_t)(((uint16_t)coordinate&255)>>4);
}
void rc_ray_64_reference(const rc_player* p,uint8_t column,rc_hit* h) {
    int16_t dx=rc_sine[(p->angle+16)&63],dy=rc_sine[p->angle];
    /* Camera plane = 0.625 * perpendicular direction. Unlike equal-angle
     * rays this parameterization gives perpendicular distance, no fisheye. */
    int16_t camera=(int16_t)column*4-158;
    int16_t rx=dx-rc_q8((int32_t)dy*camera);
    int16_t ry=dy+rc_q8((int32_t)dx*camera);
    rc_cast_reference(p,rx,ry,h);
}

static const int16_t smooth_sine[128]={
 0,12,25,37,50,62,74,86,98,109,121,131,142,152,162,171,
 181,189,198,205,213,219,226,231,237,241,245,248,251,253,255,255,
 256,255,255,253,251,248,245,241,237,231,226,219,213,205,198,189,
 181,171,162,152,142,131,121,109,98,86,74,62,50,37,25,12,
 0,-12,-25,-37,-50,-62,-74,-86,-98,-109,-121,-131,-142,-152,-162,-171,
 -181,-189,-198,-205,-213,-219,-226,-231,-237,-241,-245,-248,-251,-253,-255,-255,
 -256,-255,-255,-253,-251,-248,-245,-241,-237,-231,-226,-219,-213,-205,-198,-189,
 -181,-171,-162,-152,-142,-131,-121,-109,-98,-86,-74,-62,-50,-37,-25,-12,
};
int16_t rc_sin_reference(uint8_t angle) {return smooth_sine[angle&127];}
/* Independent frozen Q8 ray math, using an explicit expected 128-angle table. */
void rc_ray_reference(const rc_player* p,uint8_t column,rc_hit* h) {
    int16_t dx=smooth_sine[(p->angle+32)&127],dy=smooth_sine[p->angle&127];
    int16_t camera=(int16_t)column*4-158;
    rc_cast_reference(p,dx-rc_q8((int32_t)dy*camera),dy+rc_q8((int32_t)dx*camera),h);
}