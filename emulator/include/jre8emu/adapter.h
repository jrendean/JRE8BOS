#ifndef JRE8EMU_ADAPTER_H
#define JRE8EMU_ADAPTER_H
#include "avr.h"
typedef struct {
    emu_tick next;
    uint8_t bytes[256],reply[8],rates[3];
    unsigned head,count,reply_head,reply_count;
    uint8_t mode,phase,bit,byte,command,parity,id;
    bool requested,stream,parameter;
} emu_ps2_device;
typedef struct {
    emu_avr avr;
    emu_ps2_device ps2[2]; /* keyboard, mouse */
    emu_tick next,now;
    uint16_t pads[4],latched[4];
    unsigned pad_bit;
    uint8_t mouse_buttons;
    bool enabled;
} emu_adapter;
emu_result emu_adapter_load(emu_adapter *adapter,const char *path,emu_tick now);
emu_result emu_adapter_advance(emu_adapter *adapter,emu_tick until);
emu_result emu_adapter_queue(emu_adapter *adapter,uint32_t event);
void emu_adapter_host(emu_adapter *adapter,bool latch,bool clock);
void emu_adapter_bind(emu_adapter *adapter);
struct emu_state_stream;
void emu_adapter_serialize(emu_adapter *adapter,struct emu_state_stream *stream);
#endif
