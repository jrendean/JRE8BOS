#ifndef RC_WALL_H
#define RC_WALL_H
#include <stdint.h>
#include <stddef.h>
/* Private compositor leaf: height 2..144, palette color 2..15, texture 0..15.
 * Writes all 144 RAM rows normally, only even rows when rc_column_half is set.
 * Unsampled slots remain untouched; no devices or callbacks. */
typedef struct {uint8_t height,color,texture;uint8_t* pixels;} rc_wall;
typedef char rc_wall_layout[(sizeof(rc_wall)==5 && offsetof(rc_wall,pixels)==3)?1:-1];
#ifdef _Z80
#define RC_WALL_CALL __z88dk_fastcall
#else
#define RC_WALL_CALL
#endif
void rc_wall_build(rc_wall* w) RC_WALL_CALL;
#ifdef RC_WALL_CACHE_LEAF
/* Renderer-owned cache: keep one pixel buffer/mode, invalidate key[0] before
 * each frame or any external buffer write. Foreground's dirty flag owns reuse
 * between calls. The ordinary wall API above always paints unconditionally. */
extern uint8_t rc_wall_cache_key[3];
void rc_wall_cached_build(rc_wall* w) RC_WALL_CALL;
#endif
/* Renderer-only reuse eligibility: column 0..79, current actor masks already
 * built. Return the paired odd column, or 255 when old foreground could survive
 * its compositor. In the conservative path only empty foreground qualifies.
 * The C renderer owns frame lifetime, mode, motion and actual-buffer validity. */
uint8_t rc_wall_pair_tag(uint8_t column) RC_WALL_CALL;
#ifdef RC_WALL_PAIR_OVERPAINT
/* Even 36 and 38 have static foreground, but the paired odd compositor
 * overwrites every such pixel. Even 40/42/44 can leave an old dot/flash/grip. */
#define RC_PAIR_BLOCK_FIRST 40
#else
#define RC_PAIR_BLOCK_FIRST 35
#endif
/* The frozen wall raster only distinguishes the two rib textures (0/8)
 * from every other texture. A canonical cache key must preserve that test. */
#define RC_WALL_TEXTURE_KEY(texture) ((uint8_t)(((texture)&7)!=0))
#ifdef RC_WALL_COLOR_TABLE
extern const uint8_t rc_wall_colors[6];
#define RC_WALL_MATERIAL_COLOR(material) ((uint8_t)((material)<6?rc_wall_colors[(material)]:6))
#else
#define RC_WALL_MATERIAL_COLOR(material) ((material)==2?10:(material)==3?14:(material)==4?11:(material)==5?15:6)
#endif
#endif
