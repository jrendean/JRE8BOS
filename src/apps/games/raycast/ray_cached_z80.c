#include "engine.h"
#include "rays.h"
#include <string.h>
/* CPU-local cold-path adapter; shared C model/reference remains geometry.c.
 * The native leaf owns only exact camera-plane arithmetic, never game state. */
int16_t rc_ray_cos,rc_ray_sine;
static uint8_t saved_key;
static rc_ray_entry terms[RC_RAYS];
void rc_ray_setup(uint8_t column,rc_ray_entry* entry);
void rc_ray(const rc_player* p,uint8_t column,rc_hit* hit) {
    uint8_t key=(uint8_t)(p->angle|128);
    rc_ray_entry* e=&terms[column];
    if(key!=saved_key) {
        rc_ray_cos=rc_sin((uint8_t)(p->angle+32));rc_ray_sine=rc_sin(p->angle);
        saved_key=key;memset(terms,0,sizeof terms);
    }
    if(!e->tx) rc_ray_setup(column,e);
    rc_ray_cached=e;rc_cast(p,e->dx,e->dy,hit);rc_ray_cached=0;
}
