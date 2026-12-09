#ifndef RC_RENDER_ORDER_H
#define RC_RENDER_ORDER_H
#include <stdint.h>
#ifdef _Z80
#define RC_ORDER_CALL __z88dk_fastcall
#else
#define RC_ORDER_CALL
#endif
/* All 80 columns exactly once, even/odd pairs intact: 38,39,40,41,36,37,...
 * Prioritize aim/weapon without starving edges or changing the finished image. */
uint8_t rc_render_column(uint8_t index) RC_ORDER_CALL;
#endif
