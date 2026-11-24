#ifndef JRE8EMU_VIDEO_H
#define JRE8EMU_VIDEO_H
#include "vera.h"
#define EMU_VIDEO_WIDTH 640
#define EMU_VIDEO_HEIGHT 480
/* Side-effect-free frame snapshot, packed 00RRGGBB. Rev4 functional rendering;
 * no raster/fetch arbitration, collision IRQs, interlace or analog filtering. */
void emu_vera_render(const emu_vera *vera, uint32_t *pixels);
#endif
