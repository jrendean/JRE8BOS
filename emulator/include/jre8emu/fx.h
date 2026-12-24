#ifndef JRE8EMU_FX_H
#define JRE8EMU_FX_H
#include <stdbool.h>
#include <stdint.h>

/* Clocked R48 address/cache engine. Source, terms and oracle: docs/FX_RTL.md. */
enum { EMU_FX_NIBBLE=1,EMU_FX_FOURBIT=2,EMU_FX_CACHEWRITE=4,
       EMU_FX_TRANSPARENT=8,EMU_FX_CYCLE=16 };
typedef struct {
    uint32_t address[2],position[2],cache,accumulator,ib_address;
    uint16_t slope[2];
    uint8_t flags[2],data[2],control,tile,map,math,index,hop_start;
    bool times32[2],reset_sum,add_sum,poke,use_tile,calc_position,calc_tile,overflow;
    bool fetch,fetch_port,save,save_port;
    uint8_t ib_flags,ib_value;
    bool ib_write,ib_access;
} emu_fx;
typedef struct {
    uint8_t reg,dcsel,addrsel,value,vram;
    bool read,write,reset;
} emu_fx_inputs;
typedef struct { uint32_t data; uint16_t word; uint8_t nibbles; bool write,access; } emu_fx_memory;
void emu_fx_init(emu_fx *fx);
/* CTRL reset leaves the unconnected DSP accumulator intact; initialization
 * chooses deterministic zero for otherwise undefined power-on accumulator. */
void emu_fx_reset(emu_fx *fx);
void emu_fx_tick(emu_fx *fx,const emu_fx_inputs *input);
uint32_t emu_fx_output(const emu_fx *fx);
uint8_t emu_fx_cache_byte(const emu_fx *fx);
uint8_t emu_fx_fill_low(const emu_fx *fx);
uint8_t emu_fx_fill_high(const emu_fx *fx);
void emu_fx_memory_output(const emu_fx *fx,emu_fx_memory *out);
bool emu_fx_valid(const emu_fx *fx);
struct emu_state_stream;
void emu_fx_state(emu_fx *fx,struct emu_state_stream *stream);
#endif
