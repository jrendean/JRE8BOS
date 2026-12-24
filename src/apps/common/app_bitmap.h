#ifndef APP_BITMAP_H
#define APP_BITMAP_H
/* Checked opaque fill; preserves adjacent packed pixels. Checkpoint per row.
 * Optional APP_BITMAP_EVEN_RECT rejects odd x/width and omits pixel reads. */
unsigned char app_bitmap_rect(unsigned int x,unsigned int y,unsigned int width,
    unsigned int height,unsigned char color,unsigned char (*checkpoint)(void));
/* Shared 320x240 4bpp surface at $10000, with palette entries 0..15. */
/* Line endpoints/centers must be on-screen; circles clip at the edges.
 * Radius is 0..319. Zero return means invalid arguments or checkpoint stop. */
void app_bitmap_pixel(int x,int y,unsigned char color);
unsigned char app_bitmap_clear(unsigned char color,unsigned char (*checkpoint)(void));
/* Shift up 1..240 pixel rows, filling the exposed bottom with color.
 * Checkpoints occur at most 256 copied/filled bytes apart; cancellation can
 * leave a partial result. The caller owns the bitmap/VERA address ports. */
unsigned char app_bitmap_scroll_up(unsigned char pixels,unsigned char color,unsigned char (*checkpoint)(void));
unsigned char app_bitmap_line(int x,int y,int x2,int y2,unsigned char color,unsigned char (*checkpoint)(void));
unsigned char app_bitmap_circle(int x,int y,int radius,unsigned char color,unsigned char (*checkpoint)(void));
#endif
