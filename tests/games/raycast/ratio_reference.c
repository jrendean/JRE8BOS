#include <stdint.h>
/* Frozen six-step C ratio. Widen only the sign conversion to define INT_MIN;
 * the uint16_t remainder deliberately retains the former wrap semantics. */
int8_t rc_ratio_reference(int16_t side,uint16_t depth) {
    uint16_t remainder=(uint16_t)(side<0?-(int32_t)side:side);
    uint8_t result=0,n;
    if(remainder>=depth) return side<0?-64:64;
    for(n=0;n<6;++n) {
        remainder<<=1;result<<=1;
        if(remainder>=depth) {remainder-=depth;++result;}
    }
    return side<0?-(int8_t)result:(int8_t)result;
}
