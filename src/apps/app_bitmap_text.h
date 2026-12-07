#ifndef APP_BITMAP_TEXT_H
#define APP_BITMAP_TEXT_H
/* Existing console 8x8 font at $F000; bitmap at $10000. A 40x30 cell view.
 * Draws opaque foreground/background glyphs without changing font/palette.
 * CR returns to column zero; LF advances a row; other bytes select glyphs.
 * Wraps at column 40, clips at the bottom, and never scrolls the shell map.
 * APP_BITMAP_TEXT_PREFETCH opts into a faster glyph path with twelve extra
 * local bytes. Measure linked size/stack before enabling for another consumer;
 * the API, pixel result and checkpoint frequency remain the same. */
typedef struct { unsigned char x,y,foreground,background; } app_bitmap_text_cursor;
unsigned char app_bitmap_text(app_bitmap_text_cursor*,const unsigned char*,unsigned int,
                              unsigned char (*checkpoint)(void));
#endif
