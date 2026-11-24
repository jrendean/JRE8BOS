#ifndef JRE8EMU_VIDEO_H
#define JRE8EMU_VIDEO_H
#include "vera.h"
#define EMU_VIDEO_WIDTH 640
#define EMU_VIDEO_HEIGHT 480
/* Side-effect-free frame snapshot, packed 00RRGGBB. Rev4 functional rendering;
 * no pixel fetch arbitration, interlace or analog filtering. */
void emu_vera_render(const emu_vera *vera, uint32_t *pixels);
/* Sprite line composition also supplies device-time collision detection.
 * Rendering a host frame never changes the device's interrupt state. */
uint8_t emu_vera_sprite_line(const emu_vera *vera,unsigned y,uint16_t *line);
#endif
