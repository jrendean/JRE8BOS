#ifndef JRE8EMU_VERA_H
#define JRE8EMU_VERA_H

#include "sd.h"
#include "audio.h"
#include "graphics.h"
#include "fx.h"
/* Z80 board observations retain DATA/cache/MAC reads without FX events.
 * This is a measured host-cycle compatibility mode, not a different bitstream. */
enum { EMU_VERA_REV4=0,EMU_VERA_R48=1,EMU_VERA_R48_Z80=2 };
#define EMU_VERA_R48_STATE_BYTES 1605
typedef struct {
    uint32_t address,fetch_address;
    uint8_t delay,port,value,latch,cache[2];
    bool write;
} emu_vera_bus;
#define EMU_VERA_BUS_STATE_BYTES 15
typedef struct emu_vera_tag {
    emu_tick now, spi_deadline;
    emu_tick raster_next, line_irq_at;
    uint64_t frames;
    uint16_t raster_line, composer_line, composer_previous, render_y;
    uint8_t collision_frame, collisions;
    bool render_started, sprite_attrs_dirty, collision_armed;
    uint32_t address[2];
    uint8_t address_high[2], ctrl, regs[32], composer[2][4];
    uint8_t vram[0x20000];
    uint8_t spi_ctrl, spi_received, spi_sending;
    bool spi_busy;
    emu_sd card;
    emu_audio audio;
    emu_scanout scanout;
    emu_vera_bus bus;
    uint8_t profile,fx_read;
    emu_fx fx;
    emu_fx_inputs fx_pending;
    /* Dedicated display RAMs retain their masked views. CPU/graphics main-RAM
     * reads still see the unmasked writes mirrored into SPRAM. */
    uint8_t palette[512],sprite_attrs[1024];
} emu_vera;

void emu_vera_init(emu_vera *vera);
void emu_vera_reset(emu_vera *vera);
emu_result emu_vera_set_profile(emu_vera *vera,uint8_t profile);
const char *emu_vera_profile_name(uint8_t profile);
emu_result emu_vera_advance(emu_vera *vera, emu_tick until);
emu_result emu_vera_access(emu_vera *vera, uint8_t reg, emu_direction direction, uint8_t *data);
emu_result emu_vera_peek(const emu_vera *vera, uint8_t reg, uint8_t *data);
bool emu_vera_irq(const emu_vera *vera);

#endif
