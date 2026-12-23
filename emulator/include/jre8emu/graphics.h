#ifndef JRE8EMU_GRAPHICS_H
#define JRE8EMU_GRAPHICS_H
#include "bus.h"
typedef struct {
    uint32_t map_data,tile_data,render_data;
    uint16_t bus_addr,bitmap_addr,lb_index,write_index;
    uint8_t state,htile,word,next_map,render_map,xcnt,write_data;
    bool strobe,render_start,busy,write;
} emu_layer_engine;
typedef struct {
    uint32_t attr,low,high,render_data;
    uint16_t timer,bus_addr,index,dest;
    uint8_t find_state,sprite_index,state,xcnt,line,collisions,frame_collisions;
    bool start,strobe,irq;
} emu_sprite_engine;
typedef struct {
    emu_layer_engine layer[2];
    emu_sprite_engine sprite;
    uint32_t ram_data;
    bool ack[3];
} emu_graphics_engine;
typedef struct {
    const uint8_t *regs[2],*vram,*attrs;
    uint8_t *layers[2];
    uint16_t *sprites;
    unsigned line,cpu_addr;
    bool enabled[2],start,frame_done,cpu;
} emu_graphics_inputs;
/* One 25 MHz edge. Outputs and RAM use their pre-edge values, with registered
 * arbitration acknowledgements. Inputs provide the active render buffers. */
void emu_graphics_tick(emu_graphics_engine *engine,const emu_graphics_inputs *inputs);
#endif
