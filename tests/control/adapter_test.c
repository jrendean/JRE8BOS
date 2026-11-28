#include <assert.h>
#include <stdio.h>
#define main adapter_main
#include "../../src/firmware/Input/input_adapter_attiny861.c"
#undef main

static adapter_message_t event;
static void receive_mouse_byte(unsigned char value) {
    unsigned char bit, data, parity = 1;
    ps2_sample_port(PS2_PORT_MOUSE,1,1);
    ps2_sample_port(PS2_PORT_MOUSE,0,0);
    for (bit = 0; bit < 8; ++bit) {
        data = (unsigned char)((value >> bit) & 1);
        parity ^= data;
        ps2_sample_port(PS2_PORT_MOUSE,1,data);
        ps2_sample_port(PS2_PORT_MOUSE,0,data);
    }
    ps2_sample_port(PS2_PORT_MOUSE,1,parity);
    ps2_sample_port(PS2_PORT_MOUSE,0,parity);
    ps2_sample_port(PS2_PORT_MOUSE,1,1);
    ps2_sample_port(PS2_PORT_MOUSE,0,1);
    ps2_sample_port(PS2_PORT_MOUSE,1,1);
}
static void pop(unsigned char type, unsigned char lo, unsigned char hi) {
    assert(queue_pop(&event));
    assert(event.type == type && event.value_lo == lo && event.value_hi == hi);
}
int main(void) {
    unsigned char i;
    ps2_process_keyboard_byte(0x1C); /* A */
    pop(ADAPT_MSG_KEY_DOWN,0x1C,0); pop(ADAPT_MSG_KEY_CHAR,'a',0);
    ps2_process_keyboard_byte(0xF0); ps2_process_keyboard_byte(0x1C);
    pop(ADAPT_MSG_KEY_UP,0x1C,0);
    ps2_process_keyboard_byte(0xE0); ps2_process_keyboard_byte(0x6B);
    pop(ADAPT_MSG_KEY_DOWN,0x6B,1); pop(ADAPT_MSG_KEY_NAV,ADAPT_KEY_LEFT,0);
    ps2_process_keyboard_byte(0xE0); ps2_process_keyboard_byte(0xF0);
    ps2_process_keyboard_byte(0x6B); pop(ADAPT_MSG_KEY_UP,0x6B,1);
    ps2_process_keyboard_byte(0x14); ps2_process_keyboard_byte(0x21); /* Ctrl-C */
    pop(ADAPT_MSG_KEY_DOWN,0x21,0); pop(ADAPT_MSG_KEY_CHAR,3,0);
    ps2_process_keyboard_byte(0xF0); ps2_process_keyboard_byte(0x21);
    pop(ADAPT_MSG_KEY_UP,0x21,0);
    assert(!queue_pop(&event));
    mouse_enabled = 1; mouse.id = 3;
    ps2_process_mouse_byte(8); ps2_process_mouse_byte(0); ps2_process_mouse_byte(0);
    ps2_process_mouse_byte(0xFF); pop(ADAPT_MSG_MOUSE_WHEEL,0xFF,0);
    assert(event.device == ADAPT_DEV_MOUSE && !queue_pop(&event));
    for (i = 0; i < QUEUE_SIZE; ++i) (void)queue_push(ADAPT_MSG_KEY_DOWN,0,0x1C,0);
    assert(queue_overflow);
    assert(queue_pop(&event)); host_update_ready();
    assert(!queue_overflow);
    for (i = 0; i < QUEUE_SIZE - 2; ++i) assert(queue_pop(&event));
    pop(ADAPT_MSG_STATUS,ADAPT_STATUS_INPUT_LOST,0);
    assert(!queue_pop(&event));
    /* A valid standard stream remains usable after missed startup ACK. Run
     * through production falling-edge assembly, RX queue and stream parser. */
    mouse_enabled = 0; mouse.id = mouse.index = mouse.buttons = 0;
    mouse_rx_count = mouse_clock_count = 0;
    receive_mouse_byte(8); receive_mouse_byte(1); receive_mouse_byte(2);
    assert(mouse_rx_count == 3 && mouse_clock_count == 33);
    ps2_process_rx();
#if !ATTINY_MOUSE_WHEEL
    pop(ADAPT_MSG_MOUSE_MOVE,1,2);
#endif
    assert(!queue_pop(&event));
    PINA = 0xC0; PCMSK0 = (1 << PCINT6); GIMSK = (1 << PCIE0);
    mouse_last_command = 0xF4; mouse_last_reply = 0; mouse_tx_stage = 8;
    ps2_process_keyboard_byte(0x07); /* F12 telemetry survives after boot. */
    pop(ADAPT_MSG_KEY_DOWN,0x07,0);
    pop(ADAPT_MSG_STATUS,0xD0,ATTINY_MOUSE_WHEEL ? 0x1E : 0x1C);
    pop(ADAPT_MSG_STATUS,0xD1,0xF4);
    pop(ADAPT_MSG_STATUS,0xD2,0);
    pop(ADAPT_MSG_STATUS,0xD3,8);
    pop(ADAPT_MSG_STATUS,0xD4,3); pop(ADAPT_MSG_STATUS,0xD5,0);
    pop(ADAPT_MSG_STATUS,0xD6,33); pop(ADAPT_MSG_STATUS,0xD7,0);
    pop(ADAPT_MSG_STATUS,0xD8,2);
    pop(ADAPT_MSG_STATUS,0xD9,0);
    assert(event.device == ADAPT_DEV_MOUSE && !queue_pop(&event));
    ps2_process_keyboard_byte(0x78); /* F11 defers while host is reading. */
    assert(mouse_retry_requested);
    mouse_service_retry(); assert(mouse_retry_requested); /* queued key down */
    pop(ADAPT_MSG_KEY_DOWN,0x78,0);
    host_active = 1; mouse_service_retry(); assert(mouse_retry_requested);
    host_active = 0; mouse_service_retry();
    assert(!mouse_retry_requested && mouse_tx_stage == 2);
    pop(ADAPT_MSG_STATUS,0xFC,0);
    for (i = 0; i < 10; ++i) assert(queue_pop(&event));
    assert(!queue_pop(&event));
    puts("production adapter keyboard/wheel events passed"); return 0;
}
