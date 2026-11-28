#include <assert.h>
#include <stdio.h>
#define TEST_PS2_TX
#define main adapter_main
#include "../../src/firmware/Input/input_adapter_attiny861.c"
#undef main

/* Device-side vector model: sample host bits on each rising edge, independently
 * of the transmitter's internal bit counter. No AVR execution/timing claim. */
static unsigned char sent, parity, nack, fault, observed, selected_port;
static unsigned int pin_reads;
static unsigned char host_data(void) {
    unsigned char direction = selected_port ? DDRA : DDRB;
    unsigned char output = selected_port ? PORTA : PORTB;
    unsigned char mask = selected_port ? 0x80 : 0x20;
    if (!(direction & mask)) return 1;
    assert(!(output & mask)); /* Open drain: never drive a high level. */
    return 0;
}
static unsigned char device_pins(void) {
    unsigned int position = pin_reads++;
    unsigned char bit, expected;
    if (fault == 1) return 0; /* idle never releases */
    if (fault == 2 && position >= 2) return 0xC0; /* no device clock */
    if (position < 2) return 0xC0;
    if (position < 22) {
        assert(!(SREG & 0x80)); /* Host TX remains atomic. */
        assert(selected_port ? !(DDRA & 0x40) : !(DDRB & 0x10));
        if (!(position & 1)) return 0;
        bit = (unsigned char)((position - 3) / 2);
        if (bit < 8) {
            expected = (unsigned char)((sent >> bit) & 1);
            if (host_data()) observed |= (unsigned char)(1 << bit);
        } else expected = bit == 8 ? parity : 1;
        assert(host_data() == expected);
        return (unsigned char)(0x40 | (expected ? 0x80 : 0));
    }
    if (position < 24) return nack ? 0x80 : 0; /* ACK clock/read */
    if (position == 24) return 0xC0; /* ACK rising, handled by RX ISR */
    return 0; /* immediate response start, without an extra idle sample */
}
unsigned char test_mouse_pins(void) { return selected_port ? device_pins() : 0xC0; }
unsigned char test_keyboard_pins(void) { return selected_port ? 0x30 : (unsigned char)(device_pins() >> 2); }
static void reset(unsigned char value) {
    unsigned char bit;
    sent = value; observed = 0; parity = 1; nack = fault = 0; pin_reads = 0;
    for (bit = 0; bit < 8; ++bit) parity ^= (unsigned char)((value >> bit) & 1);
    DDRA = PORTA = DDRB = PORTB = 0;
    GIMSK = selected_port ? 0x90 : 0xA0; SREG = 0x80;
    ps2_rx_head[selected_port] = ps2_rx_tail[selected_port] = ps2_bit_count[selected_port] = 0;
}
static void receive_fa_after_ack(void) {
    unsigned char bit, value;
    PCINT_vect(); /* ACK rising must not be counted as response start. */
    assert(ps2_bit_count[selected_port] == 0 && ps2_clock_last[selected_port] == 1);
    PCINT_vect(); /* FA start falling, immediately after ACK. */
    assert(ps2_bit_count[selected_port] == 1);
    for (bit = 0; bit < 8; ++bit) {
        value = (unsigned char)((0xFA >> bit) & 1);
        ps2_sample_port(selected_port,1,value); ps2_sample_port(selected_port,0,value);
    }
    ps2_sample_port(selected_port,1,1); ps2_sample_port(selected_port,0,1); /* odd parity */
    ps2_sample_port(selected_port,1,1); ps2_sample_port(selected_port,0,1); /* stop */
    assert(ps2_rx_pop_wait(selected_port,&value) && value == 0xFA);
}
int main(void) {
    static const unsigned char commands[] = {0xF4,0xF6,0xF3,200,100,80,0xF2,0,0xFF};
    unsigned char i;
    for (selected_port = 0; selected_port < 2; ++selected_port) {
    for (i = 0; i < sizeof(commands); ++i) {
        reset(commands[i]);
        assert(ps2_send_byte(selected_port,sent));
        assert(observed == sent && pin_reads == 24);
        assert(SREG == 0x80 && GIMSK == (selected_port ? 0x90 : 0xA0));
        assert(selected_port ? !(DDRA & 0xC0) : !(DDRB & 0x30));
        assert(ps2_clock_last[selected_port] == 0);
        if (selected_port) assert(mouse_tx_stage == 0);
        receive_fa_after_ack();
    }
    }
    selected_port = 1;
    reset(0xF4); nack = 1;
    assert(!ps2_send_byte(1,sent) && mouse_tx_stage == 7);
    assert(SREG == 0x80 && GIMSK == 0x90);
    reset(0xF4); fault = 1;
    assert(!ps2_send_byte(1,sent) && mouse_tx_stage == 1);
    reset(0xF4); fault = 2;
    assert(!ps2_send_byte(1,sent) && mouse_tx_stage == 2);
    puts("PS/2 low-phase TX, parity, ACK and immediate FA handoff passed");
    return 0;
}
