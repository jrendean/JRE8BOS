#ifndef RC_WALL_H
#define RC_WALL_H
#include <stdint.h>
#include <stddef.h>
/* Private compositor leaf: height 2..144, palette color 2..15, texture 0..15.
 * Writes exactly the 144-byte RAM column, with no devices or callbacks. */
typedef struct {uint8_t height,color,texture;uint8_t* pixels;} rc_wall;
typedef char rc_wall_layout[(sizeof(rc_wall)==5 && offsetof(rc_wall,pixels)==3)?1:-1];
#ifdef _Z80
#define RC_WALL_CALL __z88dk_fastcall
#else
#define RC_WALL_CALL
#endif
void rc_wall_build(rc_wall* w) RC_WALL_CALL;
#endif
