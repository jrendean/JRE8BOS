#ifndef RC_FOREGROUND_H
#define RC_FOREGROUND_H
#ifdef RC_WALL_CACHE
extern unsigned char rc_foreground_written;
#endif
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
 * far-to-near actor indices. Sources/work record remain unchanged. When
 * rc_column_half is set, only even rows in the 144-byte column are painted. */
void rc_foreground_build(rc_foreground_work* f) RC_FOREGROUND_CALL;
#ifdef RC_FOREGROUND_COVERAGE
/* Native Z80 painter: exact per-column actor identity bits. Build from all
 * eight projected records before painting; hidden records have height zero.
 * Depth rejection and far-to-near order remain live in the painter. */
extern uint8_t rc_actor_columns[80];
void rc_coverage_build(const rc_billboard* actors);
#endif
#endif
