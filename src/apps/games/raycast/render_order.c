#include "render_order.h"
#if !defined(RC_ORDER_NATIVE_6502) || defined(_Z80)
uint8_t rc_render_column(uint8_t index) RC_ORDER_CALL {
    uint8_t pair=index>>1;
    return (uint8_t)((pair&1?40+(pair>>1)*2:38-(pair>>1)*2)+(index&1));
}
#endif
