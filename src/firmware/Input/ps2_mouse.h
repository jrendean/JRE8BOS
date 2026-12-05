#ifndef PS2_MOUSE_H
#define PS2_MOUSE_H

#include "adapter_protocol.h"

typedef struct {
    unsigned char packet[4];
    /* buttons is last published; observed_buttons is latest complete packet. */
    unsigned char index, id, buttons, observed_buttons;
} ps2_mouse_t;

/* command must validate the device's FA response, with bounded retry/wait. */
typedef unsigned char (*ps2_mouse_command_fn)(unsigned char value);
typedef unsigned char (*ps2_mouse_read_fn)(unsigned char* value);
typedef unsigned char (*ps2_mouse_emit_fn)(unsigned char type,
    unsigned char device, unsigned char low, unsigned char high);

unsigned char ps2_mouse_init(ps2_mouse_t* mouse,
    ps2_mouse_command_fn command, ps2_mouse_read_fn read);
/* Cold-power-on standard mouse profile: no optional rate/ID commands. */
unsigned char ps2_mouse_init_standard(ps2_mouse_t* mouse,
    ps2_mouse_command_fn command);
void ps2_mouse_byte(ps2_mouse_t* mouse, unsigned char value,
    ps2_mouse_emit_fn emit);

#endif
