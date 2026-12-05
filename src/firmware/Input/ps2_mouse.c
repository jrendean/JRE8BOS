#include "ps2_mouse.h"

unsigned char ps2_mouse_init_standard(ps2_mouse_t* mouse,
    ps2_mouse_command_fn command) {
    mouse->index = mouse->buttons = mouse->observed_buttons = mouse->id = 0;
    /* Preserve the original F6/F4 startup sequence. A missing defaults reply
     * must not prevent the enable command from being attempted. Cold power
     * cycling the mouse is required when switching from a wheel-mode image. */
    (void)command(0xF6);
    return command(0xF4);
}

unsigned char ps2_mouse_init(ps2_mouse_t* mouse,
    ps2_mouse_command_fn command, ps2_mouse_read_fn read) {
    unsigned char id;
    mouse->index = mouse->buttons = mouse->observed_buttons = 0;
    mouse->id = 0;
    if (!command(0xF6)) return 0;
    /* IntelliMouse negotiation. A standard mouse retains ID 0. On command
     * failure stop rather than guess the device's parameter/packet state. */
    if (!command(0xF3) || !command(200) || !command(0xF3) || !command(100) ||
        !command(0xF3) || !command(80)) return 0;
    if (!command(0xF2) || !read(&id)) return 0;
    if (id != 0 && id != 3 && id != 4) return 0;
    mouse->id = id;
    return command(0xF4);
}

void ps2_mouse_byte(ps2_mouse_t* mouse, unsigned char value,
    ps2_mouse_emit_fn emit) {
    unsigned char buttons, wheel;
    if (mouse->index == 0) {
        /* Status codes are special only between packets. Each is also a
         * legal X/Y/wheel payload byte and must not be stripped mid-packet. */
        if (value == 0xFA || value == 0xAA || value == 0xFE || value == 0xFC) {
            (void)emit(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, value, 0);
            return;
        }
        if (!(value & 8)) return;
    }
    mouse->packet[mouse->index++] = value;
    if (mouse->index < (mouse->id ? 4 : 3)) return;
    mouse->index = 0;
    buttons = mouse->packet[0] & 7;
    if (mouse->id == 4) buttons |= (mouse->packet[3] & 0x30) >> 1;
    mouse->observed_buttons = buttons;
    if (buttons != mouse->buttons &&
        emit(ADAPT_MSG_MOUSE_BTN, ADAPT_DEV_MOUSE, buttons, 0))
        mouse->buttons = buttons;
    /* Preserve the established signed-byte movement ABI. Overflowed motion
     * is discarded; buttons and wheel remain meaningful. */
    if (!(mouse->packet[0] & 0xC0) &&
        (mouse->packet[1] || mouse->packet[2]))
        (void)emit(ADAPT_MSG_MOUSE_MOVE, ADAPT_DEV_MOUSE,
            mouse->packet[1], mouse->packet[2]);
    if (!mouse->id) return;
    wheel = mouse->packet[3];
    if (mouse->id == 4) {
        wheel &= 15;
        if (wheel & 8) wheel |= 0xF0;
    }
    if (wheel) (void)emit(ADAPT_MSG_MOUSE_WHEEL, ADAPT_DEV_MOUSE, wheel, 0);
}
