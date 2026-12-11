/* Portable reference for the renderer-only native cache adapters. No device
 * state, callbacks or buffer writes other than the unconditional wall leaf. */
#include "wall.h"
#include "foreground.h"
void rc_wall_cached_build(rc_wall* w) RC_WALL_CALL {
    if(!rc_foreground_written && rc_wall_cache_key[0]==w->height &&
       rc_wall_cache_key[1]==w->color && rc_wall_cache_key[2]==w->texture) return;
    rc_wall_cache_key[0]=w->height;rc_wall_cache_key[1]=w->color;
    rc_wall_cache_key[2]=w->texture;rc_wall_build(w);
}
