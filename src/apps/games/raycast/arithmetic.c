#include "arithmetic.h"
uint16_t rc_reciprocal(uint16_t denominator) RC_ARITH_CALL {
    return denominator?65535u/denominator:65535u;
}
