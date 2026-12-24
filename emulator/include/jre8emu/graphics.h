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
    bool enabled[2],start,frame_done,cpu,r48;
} emu_graphics_inputs;
/* One 25 MHz edge. Outputs and RAM use their pre-edge values, with registered
 * arbitration acknowledgements. Inputs provide the active render buffers. */
void emu_graphics_tick(emu_graphics_engine *engine,const emu_graphics_inputs *inputs);
typedef struct {
    emu_graphics_engine engine;
    emu_tick clock;
    uint32_t scaled_x;
    uint16_t x,scaled_y,layer_read[2],sprite_read,palette;
    uint16_t coord_x[2],coord_y[2];
    uint8_t layers[2][2][1024],erase_index,cpu_slots;
    uint16_t sprites[2][1024],frame[640*480];
    bool bank,next_line,start,vertical,active,valid,erase,field;
} emu_scanout;
struct emu_vera_tag;
void emu_scanout_tick(struct emu_vera_tag *vera);
void emu_scanout_init(struct emu_vera_tag *vera);
struct emu_state_stream;
/* Explicit wire length, independent of compiler padding. */
#define EMU_SCANOUT_STATE_BYTES 622737
void emu_scanout_state(emu_scanout *scanout,struct emu_state_stream *stream);
#endif
