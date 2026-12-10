#ifndef RC_ARITHMETIC_H
#define RC_ARITHMETIC_H
#include <stdint.h>
#ifdef _Z80
#define RC_ARITH_CALL __z88dk_fastcall
#else
#define RC_ARITH_CALL
#endif
/* Exact floor(65535 / denominator); zero saturates to 65535. */
uint16_t rc_reciprocal(uint16_t denominator) RC_ARITH_CALL;
/* Exact renderer-only clamp of the reciprocal to 2..144. World distances and
 * game/aim arithmetic must continue using the full-precision reciprocal. */
uint8_t rc_wall_height(uint16_t distance) RC_ARITH_CALL;
#endif
