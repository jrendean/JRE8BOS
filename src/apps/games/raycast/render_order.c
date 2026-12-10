#include "render_order.h"
#if (defined(_Z80) && !defined(RC_ORDER_NATIVE_Z80)) || (!defined(_Z80) && !defined(RC_ORDER_NATIVE_6502))
uint8_t rc_render_column(uint8_t index) RC_ORDER_CALL {
    uint8_t pair=index>>1;
    return (uint8_t)((pair&1?40+(pair>>1)*2:38-(pair>>1)*2)+(index&1));
}
#endif
