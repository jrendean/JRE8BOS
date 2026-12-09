#ifndef RC_RAYS_H
#define RC_RAYS_H
#include <stdint.h>
#include <stddef.h>
/* Exact angle-only terms. Live map/player fractions never enter this cache. */
typedef struct {
    uint16_t tx,ty;
#if defined(_Z80) && !defined(RC_RECIPROCAL_ONLY_Z80)
    int16_t dx,dy;
#endif
} rc_ray_entry;
typedef char rc_ray_layout[(offsetof(rc_ray_entry,tx)==0 && offsetof(rc_ray_entry,ty)==2)?1:-1];
/* Non-null only inside rc_ray's callback-free cast scope. Direct casts use
 * their own directions/division; cleared immediately after every ray. */
extern rc_ray_entry* rc_ray_cached;
#endif
