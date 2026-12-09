#ifndef RC_FOREGROUND_H
#define RC_FOREGROUND_H
#include <stdint.h>
#include <stddef.h>
/* Precomputed spans, all rows relative to the 144-byte viewport column.
 * center is -24..104, height 4..112 for visible actors, ink is packed 4bpp. */
typedef struct {
    uint16_t depth;
    int8_t center;
    uint8_t left,right,top,height,ink,kind,head,body,chest,feet;
} rc_billboard;
typedef struct {
    uint8_t* pixels;
    const rc_billboard* actors;
    const uint8_t* order;
    uint16_t depth;
    uint8_t column,count,flash;
} rc_foreground_work;
typedef char rc_billboard_layout[(sizeof(rc_billboard)==13 && offsetof(rc_billboard,center)==2 && offsetof(rc_billboard,head)==9 && offsetof(rc_billboard,feet)==12)?1:-1];
typedef char rc_foreground_layout[(sizeof(rc_foreground_work)==11 && offsetof(rc_foreground_work,depth)==6 && offsetof(rc_foreground_work,flash)==10)?1:-1];
#ifdef _Z80
#define RC_FOREGROUND_CALL __z88dk_fastcall
#else
#define RC_FOREGROUND_CALL
#endif
/* Same C API for native leaves and reference. No I/O/callbacks. At most eight
 * far-to-near actor indices. Sources/work record remain unchanged. */
void rc_foreground_build(rc_foreground_work* f) RC_FOREGROUND_CALL;
#endif
