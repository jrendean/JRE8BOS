#include "arithmetic.h"
#ifdef RC_HEIGHT_MEMO
static uint16_t previous_distance;
static uint8_t previous_height;
#endif
/* floor(65535/d) reaches the viewport limit through d=455, and the minimum
 * height from d=21846 onwards. Zero follows the saturating reciprocal rule.
 * Cache only this pure height result, never hits, materials or wall depth. */
uint8_t rc_wall_height(uint16_t distance) RC_ARITH_CALL {
    uint8_t height;
    if(distance<=455) return 144;
    if(distance>=21846) return 2;
#ifdef RC_HEIGHT_MEMO
    /* The zero-initialized key is outside this slow-path domain. */
    if(distance==previous_distance) return previous_height;
#endif
    height=(uint8_t)rc_reciprocal(distance);
#ifdef RC_HEIGHT_MEMO
    previous_distance=distance;previous_height=height;
#endif
    return height;
}
