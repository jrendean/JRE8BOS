#include "engine.h"
#include "dda.h"
#include "arithmetic.h"
#include "rays.h"
#include <string.h>
rc_ray_entry* rc_ray_cached;
#if defined(RC_NATIVE_DDA_6502) && !defined(_Z80)
#define RC_NATIVE_DDA
#endif
/* Screen projection needs six fractional bits, not a signed long division.
 * Values outside +/-depth are already beyond even a clipped billboard. */
#if !defined(RC_RATIO_NATIVE) || !defined(_Z80)
int8_t rc_ratio64(int16_t side,uint16_t depth) {
    uint16_t remainder=(uint16_t)(side<0?-side:side);
    uint8_t result=0,n;
    if(remainder>=depth) return side<0?-64:64;
    for(n=0;n<6;++n) {
        remainder<<=1;result<<=1;
        if(remainder>=depth) {remainder-=depth;++result;}
    }
    return side<0?-(int8_t)result:(int8_t)result;
}
#endif
static uint8_t clear(int16_t x,int16_t y) {
    return (uint8_t)(!rc_cell(x-40,y-40) && !rc_cell(x+40,y-40) &&
        !rc_cell(x-40,y+40) && !rc_cell(x+40,y+40));
}
#ifndef RC_ENGINE_CLIENT
void rc_move(rc_player* p,int8_t forward,int8_t turn) {
    p->angle=(uint8_t)((p->angle+turn)&127);
    rc_walk(p,forward,0,1);
}
#endif
void rc_walk(rc_player* p,int8_t forward,int8_t strafe,uint8_t speed) {
    int16_t dx,dy,cosine,sine,divisor;
    if(!forward && !strafe) return;
    cosine=rc_sin((uint8_t)(p->angle+32));sine=rc_sin(p->angle);
    divisor=forward && strafe?12:8;
    dx=(cosine*forward-sine*strafe)/divisor;
    dy=(sine*forward+cosine*strafe)/divisor;
    while(speed--) {
        if(clear(p->x+dx,p->y)) p->x+=dx;
        if(clear(p->x,p->y+dy)) p->y+=dy;
    }
}
#if defined(RC_FUSED_CAST)
/* Resolve the checked module's live map once per native cast. This accessor
 * keeps the private assembly independent of the module table's layout. */
const uint8_t* rc_cast_map_source(void) {return rc_map;}
#else
void rc_cast(const rc_player* p,int16_t dx,int16_t dy,rc_hit* h) {
    uint16_t ax,ay,t;
    uint8_t side;
#ifdef RC_NATIVE_DDA
    /* Leaf kernels are nonreentrant; no input callbacks occur in this scope.
     * One work record avoids copying a second set of 16-bit temporaries. */
    static rc_dda d;
#else
    uint16_t tx,ty,sx,sy;
    int16_t mx=p->x>>8,my=p->y>>8,stepx=1,stepy=1;
    uint8_t i,material=1;
#endif
    uint16_t fraction,magnitude;
    uint8_t coordinate;
    if(!dx && !dy) {h->distance=32767;h->side=h->texture=0;h->material=1;return;}
    ax=(uint16_t)(dx<0?-dx:dx);ay=(uint16_t)(dy<0?-dy:dy);
    if(rc_ray_cached && !rc_ray_cached->tx) {
        rc_ray_cached->tx=ax>2?rc_reciprocal(ax):32767;
        rc_ray_cached->ty=ay>2?rc_reciprocal(ay):32767;
    }
#ifdef RC_NATIVE_DDA
    /* Saturation gives axis-parallel rays infinity without division by zero.
     * Bound to 32767 so side additions cannot wrap before the map exit. */
    d.tx=rc_ray_cached?rc_ray_cached->tx:ax>2?rc_reciprocal(ax):32767;
    d.ty=rc_ray_cached?rc_ray_cached->ty:ay>2?rc_reciprocal(ay):32767;
    d.stepx=1;d.stepy=1;
    if(dx<0) {d.stepx=-1;d.sx=(uint16_t)(p->x&255);} else d.sx=256-(p->x&255);
    if(dy<0) {d.stepy=-1;d.sy=(uint16_t)(p->y&255);} else d.sy=256-(p->y&255);
    /* Fractions are 0..256. Both partial products fit unsigned 16 bits;
     * their sum is exactly the old unsigned 32-bit product shifted by eight. */
    d.sx=ax?(uint16_t)(d.sx*(d.tx>>8)+((d.sx*(d.tx&255))>>8)):32767;
    d.sy=ay?(uint16_t)(d.sy*(d.ty>>8)+((d.sy*(d.ty&255))>>8)):32767;
    d.mx=(uint8_t)(p->x>>8);d.my=(uint8_t)(p->y>>8);
    /* The bounded native walk always takes a step and writes every result. */
    d.map=rc_map;
    rc_dda_walk(&d);t=d.distance;side=d.side;
    h->distance=t<16?16:t;h->side=side;h->material=d.material;
#else
    /* Keep the original inline C path as the shipping fallback and frame
     * comparison baseline; do not charge it a new work-record adapter. */
    tx=rc_ray_cached?rc_ray_cached->tx:ax>2?rc_reciprocal(ax):32767;
    ty=rc_ray_cached?rc_ray_cached->ty:ay>2?rc_reciprocal(ay):32767;
    if(dx<0) {stepx=-1;sx=(uint16_t)(p->x&255);} else sx=256-(p->x&255);
    if(dy<0) {stepy=-1;sy=(uint16_t)(p->y&255);} else sy=256-(p->y&255);
    sx=ax?(uint16_t)(sx*(tx>>8)+((sx*(tx&255))>>8)):32767;
    sy=ay?(uint16_t)(sy*(ty>>8)+((sy*(ty&255))>>8)):32767;
    t=256;side=0;
    for(i=0;i<32;++i) {
        if(sx<sy) {t=sx;sx+=tx;mx+=stepx;side=0;}
        else {t=sy;sy+=ty;my+=stepy;side=1;}
        if(mx<0 || mx>=16 || my<0 || my>=16) {material=1;break;}
        material=rc_map[(uint16_t)my*16+(uint16_t)mx];
        if(material) break;
    }
    h->distance=t<16?16:t;h->side=side;h->material=material;
#endif
    /* Only the fractional coordinate is needed for texture X. Expand the
     * product by bytes rather than linking a signed long multiply/divide. */
    magnitude=side?ax:ay;
    fraction=(uint16_t)((t>>8)*(magnitude&255)+(t&255)*(magnitude>>8)+(((t&255)*(magnitude&255))>>8));
    coordinate=(uint8_t)((side?p->x:p->y)+((side?dx:dy)<0?-(int16_t)(uint8_t)fraction:(int16_t)(uint8_t)fraction));
    h->texture=coordinate>>4;
}
#endif
#if defined(RC_NATIVE_RAY) && !defined(_Z80)
int16_t rc_ray_sine_source(uint8_t angle) {return rc_sin(angle);}
#elif defined(RC_NATIVE_RAY_Z80) && defined(_Z80)
/* rc_ray lives in the measured CPU-local cache adapter. */
#else
#ifdef RC_RAY_REFERENCE
static int16_t camera_offset(int16_t direction,int16_t camera) {
    uint16_t a=(uint16_t)(direction<0?-direction:direction),b=(uint16_t)(camera<0?-camera:camera);
    int16_t value=(int16_t)((a*b)>>8); /* |direction|<=256, |camera|<=158. */
    return (direction<0)!=(camera<0)?-value:value;
}
void rc_ray(const rc_player* p,uint8_t column,rc_hit* h) {
    int16_t dx=rc_sin((uint8_t)(p->angle+32)),dy=rc_sin(p->angle);
    /* Camera plane = 0.625 * perpendicular direction. Unlike equal-angle
     * rays this parameterization gives perpendicular distance, no fisheye. */
    int16_t camera=(int16_t)column*4-158;
    int16_t rx=dx-camera_offset(dy,camera);
    int16_t ry=dy+camera_offset(dx,camera);
    rc_cast(p,rx,ry,h);
}
#else
void rc_ray(const rc_player* p,uint8_t column,rc_hit* h) {
    static int16_t dx,dy;
    static uint16_t ax,ay;
    static uint8_t saved_key;
#ifdef RC_RAY_CACHE
    static rc_ray_entry rays[RC_RAYS];
    rc_ray_entry* e=&rays[column];
#endif
    uint8_t key=(uint8_t)(p->angle|128),camera;
    int16_t ox,oy;
    /* The direction is constant across a frame and while walking straight.
     * Bit 7 is a validity marker: BSS zeroing also invalidates cached launches.
     * Position/map data remain live in rc_cast, never cached here. */
    if(key!=saved_key) {
        dx=rc_sin((uint8_t)(p->angle+32));dy=rc_sin(p->angle);
        ax=(uint16_t)(dx<0?-dx:dx);ay=(uint16_t)(dy<0?-dy:dy);saved_key=key;
#ifdef RC_RAY_CACHE
        memset(rays,0,sizeof rays);
#endif
    }
    /* Q8 camera plane, same truncation toward zero as the reference. The
     * unsigned products fit 16 bits (256*158); signs depend on screen half. */
#if defined(RC_RAY_CACHE) && defined(_Z80) && !defined(RC_RECIPROCAL_ONLY_Z80)
    if(e->tx) {ox=e->dx;oy=e->dy;}
    else {
#endif
    camera=(uint8_t)(column<40?158-column*4:column*4-158);
    ox=(int16_t)((ay*camera)>>8);oy=(int16_t)((ax*camera)>>8);
    if((column<40)!=(dy<0)) ox=-ox;
    if((column<40)!=(dx<0)) oy=-oy;
#if defined(RC_RAY_CACHE) && defined(_Z80) && !defined(RC_RECIPROCAL_ONLY_Z80)
        ox=dx-ox;oy=dy+oy;e->dx=ox;e->dy=oy;
    }
#endif
#ifdef RC_RAY_CACHE
    /* Native cast fills a zero entry lazily. Every valid reciprocal is >0. */
    rc_ray_cached=e;
#if defined(_Z80) && !defined(RC_RECIPROCAL_ONLY_Z80)
    rc_cast(p,ox,oy,h);
#else
    rc_cast(p,dx-ox,dy+oy,h);
#endif
    rc_ray_cached=0;
#else
    rc_cast(p,dx-ox,dy+oy,h);
#endif
}
#endif
#endif
uint8_t rc_damage_direction(const rc_player* p,const rc_enemy* enemy) {
    int16_t depth,side,ahead;
    rc_project(p,enemy->x,enemy->y,&depth,&side);ahead=depth<0?-depth:depth;
    if(side>ahead) return 1;
    if(side<-ahead) return 3;
    return depth<0?2:0;
}
