#include "arithmetic.h"
#ifdef RC_RECIP_TABLE
extern const uint16_t rc_small_recip[304];
#endif
uint16_t rc_reciprocal(uint16_t denominator) RC_ARITH_CALL {
#ifdef RC_RECIP_TABLE
    if(denominator<304) return rc_small_recip[denominator];
#endif
    if(denominator==256) return 255;
    return denominator?65535u/denominator:65535u;
}
