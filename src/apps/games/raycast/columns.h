#ifndef RC_COLUMNS_H
#define RC_COLUMNS_H
#include <stdint.h>
/* Fixed viewport: 80 byte pairs x144 rows at $11400, stride160. Source144
 * bytes may cross RAM pages. Paired transport leaves CTRL=0. DATA1's prior
 * address/increment is captured/restored once across the graphics session. */
void rc_columns_capture(void);
void rc_columns_restore(void);
extern uint8_t rc_column_half;
void rc_column_write(const uint8_t* pixels,uint8_t column);
#ifdef _Z80
void rc_column_pair_span(const uint8_t* pixels) __z88dk_fastcall;
#else
void rc_column_pair_span(const uint8_t* pixels);
#endif
#endif
