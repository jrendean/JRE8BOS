#include <stdint.h>
/* Shared by composition and transport; stable throughout a callback-free
 * column. Normal rows are dense, 40R writes only even source-row slots. */
uint8_t rc_column_half;
#ifdef RC_WALL_CACHE
/* Nonzero means foreground may have changed the wall's RAM pixels. */
uint8_t rc_foreground_written;
#ifdef RC_WALL_CACHE_LEAF
uint8_t rc_wall_cache_key[3];
#endif
#endif
#ifdef RC_WALL_COLOR_TABLE
/* Preserve the original fallback for zero/one and out-of-range materials. */
const uint8_t rc_wall_colors[6]={6,6,10,14,11,15};
#endif
