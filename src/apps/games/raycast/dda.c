#include "dda.h"
/* C reference and selectable fallback for the native grid-walk leaf. */
void rc_dda_walk(rc_dda* d) RC_DDA_CALL {
    uint8_t n;
    for(n=0;n<32;++n) {
        if(d->sx<d->sy) {d->distance=d->sx;d->sx+=d->tx;d->mx=(uint8_t)(d->mx+d->stepx);d->side=0;}
        else {d->distance=d->sy;d->sy+=d->ty;d->my=(uint8_t)(d->my+d->stepy);d->side=1;}
        if(d->mx>=16 || d->my>=16) {d->material=1;return;}
        d->material=d->map[(unsigned int)d->my*16+d->mx];
        if(d->material) return;
    }
}
