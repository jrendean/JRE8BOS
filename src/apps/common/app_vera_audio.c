#include "app_platform_vera.h"
#include "app_vera_gfx.h"
#include "app_vera_audio.h"

unsigned char app_vera_psg_set(unsigned char channel, unsigned int frequency,
    unsigned char volume, unsigned char waveform, unsigned char route) {
    unsigned long address;
    if (channel >= 16 || volume > 63 || (route & 0x3F)) return 0;
    address = 0x1F9C0UL + (unsigned long)channel * 4UL;
    app_vera_set_vram_addr(address + 2, 0);
    app_platform_vera_write_reg(3, 0);
    app_vera_set_vram_addr(address, 0x10);
    app_platform_vera_write_reg(3, (unsigned char)frequency);
    app_platform_vera_write_reg(3, (unsigned char)(frequency >> 8));
    app_platform_vera_write_reg(3, 0);
    app_platform_vera_write_reg(3, waveform);
    app_vera_set_vram_addr(address + 2, 0);
    app_platform_vera_write_reg(3, (unsigned char)(route | volume));
    return 1;
}
void app_vera_psg_stop_all(void) {
    unsigned char i;
    app_vera_set_vram_addr(0x1F9C0UL, 0x10);
    for (i = 0; i < 64; ++i) app_platform_vera_write_reg(3, 0);
}
