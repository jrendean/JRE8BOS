#ifndef JRE8EMU_LCD_H
#define JRE8EMU_LCD_H
#include "gpio.h"
/* Side-effect-free 20x4 presentation, matching the guest driver's row offsets.
 * Five low bits per raster row, leftmost dot in bit 4. Printable ASCII uses
 * a representative 5x8 font; installed CGROM variant is not yet confirmed. */
void emu_lcd_cell(const emu_gpio *gpio,unsigned column,unsigned row,uint8_t dots[8]);
/* Full cell, including the 11th cursor row for one-line 5x10 mode.
 * Returns active raster rows (8 or 11). Unknown CGROM remains representative. */
unsigned emu_lcd_cell_rows(const emu_gpio *gpio,unsigned column,unsigned row,uint8_t dots[11]);
#endif
