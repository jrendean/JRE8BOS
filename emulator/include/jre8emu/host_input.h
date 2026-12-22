#ifndef JRE8EMU_HOST_INPUT_H
#define JRE8EMU_HOST_INPUT_H
#include "gpio.h"
#define EMU_HOST_INPUT_CAPACITY 2048
/* Functional ATtiny host-protocol tier, based on src/firmware/Input.
 * No PS/2 electrical timing or AVR instruction execution. */
typedef struct {
    uint32_t packets[EMU_HOST_INPUT_CAPACITY];
    unsigned head,count;
    bool held[512],caps,lost;
    uint8_t mouse_buttons;
    uint16_t snes[4];
    uint64_t overflow;
} emu_host_input;
emu_result emu_host_key(emu_host_input *input,uint8_t scan,bool extended,bool down);
emu_result emu_host_mouse(emu_host_input *input,int dx,int dy,uint8_t buttons);
emu_result emu_host_wheel(emu_host_input *input,int delta);
emu_result emu_host_snes(emu_host_input *input,unsigned port,uint16_t buttons);
void emu_host_release(emu_host_input *input);
void emu_host_input_drain(emu_host_input *input,emu_gpio *gpio);
#endif
