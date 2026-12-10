#ifndef RC_RAYS_H
#define RC_RAYS_H
#include <stdint.h>
#include <stddef.h>
#include "model.h"
/* Exact angle-only terms. Live map/player fractions never enter this cache. */
typedef struct {
    uint16_t tx,ty;
#if defined(_Z80) && !defined(RC_RECIPROCAL_ONLY_Z80)
    int16_t dx,dy;
#endif
} rc_ray_entry;
typedef char rc_ray_layout[(offsetof(rc_ray_entry,tx)==0 && offsetof(rc_ray_entry,ty)==2)?1:-1];
#if defined(_Z80) && !defined(RC_RECIPROCAL_ONLY_Z80)
typedef char rc_ray_vector_layout[(sizeof(rc_ray_entry)==8 && offsetof(rc_ray_entry,dx)==4 && offsetof(rc_ray_entry,dy)==6)?1:-1];
#endif
/* Non-null only inside rc_ray's callback-free cast scope. Direct casts use
 * their own directions/division; cleared immediately after every ray. */
extern rc_ray_entry* rc_ray_cached;
#ifdef RC_FRAME_RAYS
/* Begin once after selecting the frame camera angle. Ready rays accept live
 * position/map changes; changing angle requires begin again. */
void rc_ray_begin(const rc_player* p);
void rc_ray_ready(const rc_player* p,uint8_t column,rc_hit* hit);
#endif
#endif
