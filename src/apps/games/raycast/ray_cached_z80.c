#include "engine.h"
#include "rays.h"
/* CPU-local cold-path adapter; shared C model/reference remains geometry.c.
 * The native leaf owns only exact camera-plane arithmetic, never game state. */
int16_t rc_ray_cos,rc_ray_sine;
#ifdef RC_RAY_ABS_CACHE
uint16_t rc_ray_abs_cos,rc_ray_abs_sine;
#endif
static uint8_t saved_key;
#ifdef RC_RAY_READY_NATIVE
/* Private CPU leaf linkage; the C angle owner still invalidates this array. */
rc_ray_entry rc_ray_terms[RC_RAYS];
#define terms rc_ray_terms
#else
static rc_ray_entry terms[RC_RAYS];
#endif
void rc_ray_setup(uint8_t column,rc_ray_entry* entry);
void rc_ray_invalidate(rc_ray_entry* entries) __z88dk_fastcall;
#ifdef RC_FRAME_RAYS
/* The renderer calls this once for its stable frame angle. Column checkpoints
 * queue input but never mutate the camera. Fractions and map reads stay live. */
void rc_ray_begin(const rc_player* p) {
    uint8_t key=(uint8_t)(p->angle|128);
    if(key!=saved_key) {
        rc_ray_cos=rc_sin((uint8_t)(p->angle+32));rc_ray_sine=rc_sin(p->angle);
#ifdef RC_RAY_ABS_CACHE
        /* The 65C02 adapter already keeps these angle-only magnitudes.
         * Compute them once here rather than in every native column setup. */
        rc_ray_abs_cos=(uint16_t)(rc_ray_cos<0?-rc_ray_cos:rc_ray_cos);
        rc_ray_abs_sine=(uint16_t)(rc_ray_sine<0?-rc_ray_sine:rc_ray_sine);
#endif
        saved_key=key;rc_ray_invalidate(terms);
    }
}
#ifndef RC_RAY_READY_NATIVE
void rc_ray_ready(const rc_player* p,uint8_t column,rc_hit* hit) {
    rc_ray_entry* e=&terms[column];
    if(!e->tx) rc_ray_setup(column,e);
    rc_ray_cached=e;rc_cast(p,e->dx,e->dy,hit);rc_ray_cached=0;
}
#endif
#ifndef RC_ENGINE_CLIENT
/* Keep the ordinary C API for independent callers and portable fixtures. */
void rc_ray(const rc_player* p,uint8_t column,rc_hit* hit) {
    rc_ray_begin(p);rc_ray_ready(p,column,hit);
}
#endif
#else
void rc_ray(const rc_player* p,uint8_t column,rc_hit* hit) {
    uint8_t key=(uint8_t)(p->angle|128);
    rc_ray_entry* e=&terms[column];
    if(key!=saved_key) {
        rc_ray_cos=rc_sin((uint8_t)(p->angle+32));rc_ray_sine=rc_sin(p->angle);
        saved_key=key;rc_ray_invalidate(terms);
    }
    if(!e->tx) rc_ray_setup(column,e);
    rc_ray_cached=e;rc_cast(p,e->dx,e->dy,hit);rc_ray_cached=0;
}
#endif
