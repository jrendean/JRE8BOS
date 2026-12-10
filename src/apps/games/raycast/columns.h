#ifndef RC_COLUMNS_H
#define RC_COLUMNS_H
#include <stdint.h>
/* Fixed viewport: 80 byte pairs x144 rows at $11400, stride160. Source144
 * RAM bytes may cross pages and must remain unchanged until return. Paired
 * transport leaves CTRL=0. DATA1's prior
 * address/increment is captured/restored once across the graphics session. */
void rc_columns_capture(void);
void rc_columns_restore(void);
/* Begin a render batch with CTRL=0. Each writer and intervening game
 * checkpoint/audio/input path must leave CTRL=0; guest trace asserts this.
 * Keep rc_column_half stable for the batch; begin again after changing mode. */
void rc_columns_begin(void);
extern uint8_t rc_column_half;
void rc_column_write(const uint8_t* pixels,uint8_t column);
#ifdef RC_COLUMN_ROWS
/* Source rows in the existing 144-slot layout. Clip to the viewport and, in
 * half mode, write only even source rows. Zero count performs no I/O. */
void rc_column_write_rows(const uint8_t* pixels,uint8_t column,uint8_t row,uint8_t count);
typedef struct {const uint8_t* pixels;uint8_t count;} rc_column_span;
#ifdef _Z80
void rc_column_pair_rows(const rc_column_span*) __z88dk_fastcall;
#else
void rc_column_pair_rows(const rc_column_span*);
#endif
#endif
#ifdef _Z80
void rc_column_pair_span(const uint8_t* pixels) __z88dk_fastcall;
#else
void rc_column_pair_span(const uint8_t* pixels);
#endif
#endif
