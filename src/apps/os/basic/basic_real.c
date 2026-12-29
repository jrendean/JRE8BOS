#include "basic.h"
#include "basic_real.h"

/* Arithmetic retains three extra bits. A discarded nonzero tail sticks
 * to the bottom bit, distinguishing an exact tie from a larger remainder.
 * Both guest compilers have 32-bit long, neither needs a 64-bit product. */
#define SIGN 0x00800000UL
#define HIDDEN 0x00800000UL
#define UNIT (HIDDEN<<3)
#define BIAS 129
#ifdef __CC65__
/* The 6502 supplies compact bytewise primitives in basic_real.s. */
uint32_t significand(basic_single);
uint32_t shift(uint32_t);
unsigned char pack(basic_single*,uint32_t,int,unsigned char);
#else
static uint32_t significand(basic_single v) {
    return ((v&(HIDDEN-1))|HIDDEN)<<3;
}
static uint32_t shift(uint32_t n) { return (n>>1)|(n&1); }

/* Round once at the result boundary. Keep the previous target on error. */
static unsigned char pack(basic_single* out,uint32_t mag,int exponent,unsigned char negative) {
    if(!mag) { *out=0; return BASIC_OK; }
    while(mag<UNIT) { mag<<=1; --exponent; }
    if(mag>=2*UNIT) { mag=shift(mag); ++exponent; }
    if(exponent<=0) { *out=0; return BASIC_OK; }
    if((mag&7)>4 || (mag&15)==12) mag+=8;
    if(mag>=2*UNIT) { mag>>=1; ++exponent; }
    if(exponent>255) return BASIC_RANGE;
    *out=((uint32_t)exponent<<24)|((mag>>3)&(HIDDEN-1))|(negative?SIGN:0);
    return BASIC_OK;
}
#endif
basic_single basic_from_magnitude(uint32_t mag) {
    basic_single out;
    (void)pack(&out,mag<<3,BIAS+23,0);
    return out;
}
#ifndef __CC65__
signed char basic_order(basic_single a,basic_single v) {
    if(a==v) return 0;
    if((a^v)&0x00800000UL) return (a&0x00800000UL)?-1:1;
    return (a<v) ^ ((a&0x00800000UL)!=0)?-1:1;
}
basic_single basic_from_int(int value) {
    if(value<0) return basic_from_magnitude((uint32_t)(-(long)value))|SIGN;
    return basic_from_magnitude((uint32_t)value);
}
unsigned char basic_to_int(basic_single value,int* result) {
    int exponent=(int)(value>>24);
    uint32_t mag;
    if(exponent>=BIAS+16) return BASIC_RANGE;
    if(exponent<BIAS-1) { *result=0; return BASIC_OK; }
    mag=significand(value);
    while(exponent++<BIAS+23) mag=shift(mag);
    mag=(mag+3+((mag>>3)&1))>>3;
    if(mag>((value&SIGN)?32768UL:32767UL)) return BASIC_RANGE;
    *result=(int)((value&SIGN)?-(long)mag:(long)mag);
    return BASIC_OK;
}
#endif
unsigned char basic_calculate(basic_single* left,basic_single right,char operation) {
    basic_single a=*left;
    uint32_t x,y,result;
    int exponent=(int)(a>>24),other=(int)(right>>24);
    unsigned char count,negative;
    if(operation=='+' || operation=='-') {
        if(!other) return BASIC_OK;
        if(operation=='-') right^=SIGN;
        if(!exponent) { *left=right; return BASIC_OK; }
        if((a|SIGN)<(right|SIGN)) {
            a=right; right=*left;
            exponent=(int)(a>>24); other=(int)(right>>24);
        }
        x=significand(a); y=significand(right);
        count=(unsigned char)(exponent-other);
        if(count>27) y=1;
        else while(count--) y=shift(y);
        result=(a^right)&SIGN?x-y:x+y;
        negative=(unsigned char)((a&SIGN)!=0);
    } else {
        if(operation!='/' && operation!='*') return BASIC_SYNTAX;
        if(!other && operation=='/') return BASIC_DIVZERO;
        if(!exponent || !other) { *left=0; return BASIC_OK; }
        x=significand(a); y=significand(right);
        negative=(unsigned char)(((a^right)&SIGN)!=0);
        result=0;
        if(operation=='*') {
            /* Shift the partial product, so its peak is below four units. */
            exponent+=other-BIAS;
            y>>=3;
            for(count=0;count<24;++count) {
                if(count) result=shift(result);
                if(y&1) result+=x;
                y>>=1;
            }
        } else {
            exponent-=other-BIAS;
            if(x<y) { x<<=1; --exponent; }
            for(count=0;count<27;++count) {
                result<<=1;
                if(x>=y) { x-=y; ++result; }
                x<<=1;
            }
            if(x) result|=1;
        }
    }
    return pack(left,result,exponent,negative);
}
