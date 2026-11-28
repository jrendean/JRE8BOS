#include <assert.h>
#include <stdio.h>
#include "ps2_mouse.h"

static const unsigned char sequence[] = {0xF6,0xF3,200,0xF3,100,0xF3,80,0xF2,0xF4};
static unsigned char commands, fail_at, identity, read_ok, reject;
static unsigned char standard_commands, standard_failure;
static adapter_message_t events[16];
static unsigned char count;
static ps2_mouse_t mouse;

static unsigned char command(unsigned char value) {
    assert(commands < sizeof(sequence) && value == sequence[commands]);
    ++commands;
    return commands != fail_at;
}
static unsigned char read_id(unsigned char* value) {
    assert(commands == 8);
    *value = identity;
    return read_ok;
}
static unsigned char standard_command(unsigned char value) {
    assert(standard_commands < 2);
    assert(value == (standard_commands ? 0xF4 : 0xF6));
    ++standard_commands;
    return standard_commands != standard_failure;
}
static unsigned char emit(unsigned char type, unsigned char device,
    unsigned char low, unsigned char high) {
    assert(device == ADAPT_DEV_MOUSE);
    if (reject) return 0;
    assert(count < 16);
    events[count].type = type;
    events[count].value_lo = low;
    events[count++].value_hi = high;
    return 1;
}
static void init(unsigned char id) {
    identity = id; read_ok = 1; commands = fail_at = count = reject = 0;
    assert(ps2_mouse_init(&mouse, command, read_id));
    assert(commands == sizeof(sequence) && mouse.id == id);
}
static void byte(unsigned char value) { ps2_mouse_byte(&mouse, value, emit); }
static void packet(unsigned char flags, unsigned char x, unsigned char y,
    unsigned char wheel) {
    byte(flags); byte(x); byte(y);
    if (mouse.id) byte(wheel);
}

int main(void) {
    unsigned char i;
    init(0);
    byte(0); /* reject non-header */
    packet(9, 0xFA, 0xAA, 0); /* payload is not an ACK/self-test */
    assert(count == 2 && events[0].type == ADAPT_MSG_MOUSE_BTN);
    assert(events[1].type == ADAPT_MSG_MOUSE_MOVE &&
        events[1].value_lo == 0xFA && events[1].value_hi == 0xAA);
    packet(9, 0, 0, 0); assert(count == 2); /* unchanged buttons */
    packet(0xC8, 12, 13, 0); /* overflow suppresses only motion */
    assert(count == 3 && events[2].value_lo == 0);
    init(3);
    byte(8); byte(0); byte(0); assert(count == 0); byte(0xFF);
    assert(count == 1 && events[0].type == ADAPT_MSG_MOUSE_WHEEL &&
        events[0].value_lo == 0xFF && events[0].value_hi == 0);
    packet(8, 0xFE, 0xFC, 0xFA);
    assert(count == 3 && events[1].type == ADAPT_MSG_MOUSE_MOVE &&
        events[2].value_lo == 0xFA);
    init(4);
    packet(8, 0, 0, 0x3F);
    assert(count == 2 && events[0].value_lo == 0x18 && events[1].value_lo == 0xFF);
    packet(8, 0, 0, 0);
    assert(count == 3 && events[2].type == ADAPT_MSG_MOUSE_BTN && events[2].value_lo == 0);
    init(0); reject = 1; packet(9, 0, 0, 0); reject = 0;
    packet(9, 0, 0, 0); /* retry an unqueued button state */
    assert(count == 1 && events[0].value_lo == 1);
    for (i = 1; i <= sizeof(sequence); ++i) {
        commands = 0; fail_at = i;
        assert(!ps2_mouse_init(&mouse, command, read_id));
        assert(commands == i);
    }
    commands = fail_at = 0; read_ok = 0;
    assert(!ps2_mouse_init(&mouse, command, read_id) && commands == 8);
    commands = 0; read_ok = 1; identity = 2;
    assert(!ps2_mouse_init(&mouse, command, read_id) && commands == 8);
    /* Optional wheel commands must not gate ordinary mouse input. */
    standard_commands = standard_failure = 0;
    assert(ps2_mouse_init_standard(&mouse,standard_command));
    assert(standard_commands == 2 && mouse.id == 0 && mouse.index == 0);
    count = 0; packet(8,1,2,0);
    assert(count == 1 && events[0].type == ADAPT_MSG_MOUSE_MOVE);
    standard_commands = 0; standard_failure = 1;
    assert(ps2_mouse_init_standard(&mouse,standard_command));
    assert(standard_commands == 2); /* F4 attempted after failed F6 reply. */
    standard_commands = 0; standard_failure = 2;
    assert(!ps2_mouse_init_standard(&mouse,standard_command));
    puts("mouse negotiation/packet tests passed");
    return 0;
}
