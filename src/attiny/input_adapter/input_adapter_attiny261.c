#include <avr/io.h>
#include <avr/interrupt.h>

#include "adapter_protocol.h"

/*
 * First-pass ATtiny261A input adapter firmware.
 *
 * Pin assignments are symbolic port bits for the prototype board:
 *
 *   Host: PB0 latch in, PB1 clock in, PB2 data out, PB3 ready out
 *   PS/2: PB4 clock in, PB5 data in
 *   SNES: PA0 latch out, PA1 clock out, PA2 data1 in, PA3 data2 in
 *
 * The host-facing protocol shifts each 32-bit message LSB-first. DATA is valid
 * immediately after LATCH rises; the adapter advances to the next bit on each
 * host CLOCK rising edge.
 */

#define HOST_LATCH_BIT 0
#define HOST_CLOCK_BIT 1
#define HOST_DATA_BIT  2
#define HOST_READY_BIT 3
#define PS2_CLOCK_BIT  4
#define PS2_DATA_BIT   5

#define SNES_LATCH_BIT 0
#define SNES_CLOCK_BIT 1
#define SNES_DATA1_BIT 2
#define SNES_DATA2_BIT 3

#define QUEUE_SIZE 8
#define SNES_POLL_DIVIDER 120
#define PS2_FRAME_TIMEOUT 4000

static volatile adapter_message_t queue[QUEUE_SIZE];
static volatile unsigned char queue_head;
static volatile unsigned char queue_tail;

static adapter_message_t host_message;
static unsigned char host_bit_index;
static unsigned char host_active;
static unsigned char host_latch_last;
static unsigned char host_clock_last;

static volatile unsigned char ps2_clock_last = 1;
static volatile unsigned char ps2_bit_count;
static volatile unsigned char ps2_byte;
static volatile unsigned char ps2_break_pending;
static volatile unsigned int ps2_idle_ticks;
static unsigned char ps2_shift_down;

static unsigned int snes_last_state[2];

static unsigned char queue_next(unsigned char index) {
    index++;
    if (index >= QUEUE_SIZE) {
        index = 0;
    }
    return index;
}

static unsigned char queue_is_empty(void) {
    return (unsigned char)(queue_tail == queue_head);
}

static unsigned char queue_push(unsigned char type,
                                unsigned char device,
                                unsigned char value_lo,
                                unsigned char value_hi) {
    unsigned char next = queue_next(queue_head);

    if (next == queue_tail) {
        return 0;
    }

    queue[queue_head].type = type;
    queue[queue_head].device = device;
    queue[queue_head].value_lo = value_lo;
    queue[queue_head].value_hi = value_hi;
    queue_head = next;
    return 1;
}

static unsigned char queue_pop(adapter_message_t* message) {
    if (queue_tail == queue_head) {
        message->type = ADAPT_MSG_NONE;
        message->device = 0;
        message->value_lo = 0;
        message->value_hi = 0;
        return 0;
    }

    *message = queue[queue_tail];
    queue_tail = queue_next(queue_tail);
    return 1;
}

static void small_delay(void) {
    volatile unsigned char i;

    for (i = 0; i < 8; i++) {
    }
}

static void host_set_data(unsigned char high) {
    if (high) {
        PORTB |= (unsigned char)(1 << HOST_DATA_BIT);
    } else {
        PORTB &= (unsigned char)~(1 << HOST_DATA_BIT);
    }
}

static unsigned char host_message_bit(unsigned char bit_index) {
    unsigned char byte_index = (unsigned char)(bit_index >> 3);
    unsigned char bit_mask = (unsigned char)(1 << (bit_index & 7));
    unsigned char value;

    if (byte_index == 0) {
        value = host_message.type;
    } else if (byte_index == 1) {
        value = host_message.device;
    } else if (byte_index == 2) {
        value = host_message.value_lo;
    } else {
        value = host_message.value_hi;
    }

    return (unsigned char)((value & bit_mask) != 0);
}

static void host_update_ready(void) {
    if (!queue_is_empty()) {
        PORTB |= (unsigned char)(1 << HOST_READY_BIT);
    } else {
        PORTB &= (unsigned char)~(1 << HOST_READY_BIT);
    }
}

static void hardware_init(void) {
    CLKPR = (unsigned char)(1 << CLKPCE);
    CLKPR = 0;

    DDRA |= (unsigned char)((1 << SNES_LATCH_BIT) | (1 << SNES_CLOCK_BIT));
    DDRA &= (unsigned char)~((1 << SNES_DATA1_BIT) | (1 << SNES_DATA2_BIT));
    PORTA |= (unsigned char)((1 << SNES_DATA1_BIT) | (1 << SNES_DATA2_BIT));
    PORTA &= (unsigned char)~((1 << SNES_LATCH_BIT) | (1 << SNES_CLOCK_BIT));

    DDRB &= (unsigned char)~((1 << HOST_LATCH_BIT) |
                             (1 << HOST_CLOCK_BIT) |
                             (1 << PS2_CLOCK_BIT) |
                             (1 << PS2_DATA_BIT));
    DDRB |= (unsigned char)((1 << HOST_DATA_BIT) | (1 << HOST_READY_BIT));
    PORTB |= (unsigned char)((1 << HOST_LATCH_BIT) |
                             (1 << HOST_CLOCK_BIT) |
                             (1 << PS2_CLOCK_BIT) |
                             (1 << PS2_DATA_BIT));
    PORTB &= (unsigned char)~((1 << HOST_DATA_BIT) | (1 << HOST_READY_BIT));

    ps2_clock_last = (unsigned char)((PINB & (1 << PS2_CLOCK_BIT)) != 0);
    PCMSK1 |= (unsigned char)(1 << PCINT12);
    GIFR |= (unsigned char)(1 << PCIF);
    GIMSK |= (unsigned char)(1 << PCIE1);
    sei();
}

static unsigned char ps2_translate_set2(unsigned char value) {
    switch (value) {
        case 0x0E: return '`';
        case 0x15: return ps2_shift_down ? 'Q' : 'q';
        case 0x16: return ps2_shift_down ? '!' : '1';
        case 0x1A: return ps2_shift_down ? 'Z' : 'z';
        case 0x1B: return ps2_shift_down ? 'S' : 's';
        case 0x1C: return ps2_shift_down ? 'A' : 'a';
        case 0x1D: return ps2_shift_down ? 'W' : 'w';
        case 0x1E: return ps2_shift_down ? '@' : '2';
        case 0x21: return ps2_shift_down ? 'C' : 'c';
        case 0x22: return ps2_shift_down ? 'X' : 'x';
        case 0x23: return ps2_shift_down ? 'D' : 'd';
        case 0x24: return ps2_shift_down ? 'E' : 'e';
        case 0x25: return ps2_shift_down ? '$' : '4';
        case 0x26: return ps2_shift_down ? '#' : '3';
        case 0x29: return ' ';
        case 0x2A: return ps2_shift_down ? 'V' : 'v';
        case 0x2B: return ps2_shift_down ? 'F' : 'f';
        case 0x2C: return ps2_shift_down ? 'T' : 't';
        case 0x2D: return ps2_shift_down ? 'R' : 'r';
        case 0x2E: return ps2_shift_down ? '%' : '5';
        case 0x31: return ps2_shift_down ? 'N' : 'n';
        case 0x32: return ps2_shift_down ? 'B' : 'b';
        case 0x33: return ps2_shift_down ? 'H' : 'h';
        case 0x34: return ps2_shift_down ? 'G' : 'g';
        case 0x35: return ps2_shift_down ? 'Y' : 'y';
        case 0x36: return ps2_shift_down ? '^' : '6';
        case 0x3A: return ps2_shift_down ? 'M' : 'm';
        case 0x3B: return ps2_shift_down ? 'J' : 'j';
        case 0x3C: return ps2_shift_down ? 'U' : 'u';
        case 0x3D: return ps2_shift_down ? '&' : '7';
        case 0x3E: return ps2_shift_down ? '*' : '8';
        case 0x41: return ps2_shift_down ? '<' : ',';
        case 0x42: return ps2_shift_down ? 'K' : 'k';
        case 0x43: return ps2_shift_down ? 'I' : 'i';
        case 0x44: return ps2_shift_down ? 'O' : 'o';
        case 0x45: return ps2_shift_down ? ')' : '0';
        case 0x46: return ps2_shift_down ? '(' : '9';
        case 0x49: return ps2_shift_down ? '>' : '.';
        case 0x4A: return ps2_shift_down ? '?' : '/';
        case 0x4B: return ps2_shift_down ? 'L' : 'l';
        case 0x4C: return ps2_shift_down ? ':' : ';';
        case 0x4D: return ps2_shift_down ? 'P' : 'p';
        case 0x4E: return ps2_shift_down ? '_' : '-';
        case 0x52: return ps2_shift_down ? '"' : '\'';
        case 0x54: return ps2_shift_down ? '{' : '[';
        case 0x55: return ps2_shift_down ? '+' : '=';
        case 0x5A: return '\r';
        case 0x5B: return ps2_shift_down ? '}' : ']';
        case 0x5D: return ps2_shift_down ? '|' : '\\';
        case 0x66: return '\b';
        case 0x71: return 0x7F;
        case 0x76: return 0x1B;
        default: return 0;
    }
}

static void ps2_queue_key_down(unsigned char value) {
    unsigned char ch;

    if (value == 0x12 || value == 0x59) {
        ps2_shift_down = 1;
    }

    ch = ps2_translate_set2(value);
    if (ch != 0) {
        (void)queue_push(ADAPT_MSG_KEY_CHAR, ADAPT_DEV_KEYBOARD, ch, 0);
    } else {
        (void)queue_push(ADAPT_MSG_KEY_DOWN, ADAPT_DEV_KEYBOARD, value, 0);
    }
}

static void ps2_queue_key_up(unsigned char value) {
    if (value == 0x12 || value == 0x59) {
        ps2_shift_down = 0;
    }
}

static void ps2_queue_byte(unsigned char value) {
    if (value == 0xAA || value == 0xFA || value == 0xFE || value == 0xFC) {
        (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_KEYBOARD, value, 0);
        return;
    }

    if (value == 0xF0) {
        ps2_break_pending = 1;
        return;
    }

    if (ps2_break_pending) {
        ps2_break_pending = 0;
        ps2_queue_key_up(value);
    } else if ((value & 0x80) != 0) {
        ps2_queue_key_up((unsigned char)(value & 0x7F));
    } else {
        ps2_queue_key_down(value);
    }
}

ISR(PCINT_vect) {
    unsigned char clock_now = (unsigned char)((PINB & (1 << PS2_CLOCK_BIT)) != 0);
    unsigned char data_now;

    if (ps2_clock_last && !clock_now) {
        data_now = (unsigned char)((PINB & (1 << PS2_DATA_BIT)) != 0);
        ps2_idle_ticks = 0;

        if (ps2_bit_count == 0) {
            if (!data_now) {
                ps2_byte = 0;
                ps2_bit_count = 1;
            }
        } else if (ps2_bit_count <= 8) {
            if (data_now) {
                ps2_byte |= (unsigned char)(1 << (ps2_bit_count - 1));
            }
            ps2_bit_count++;
        } else if (ps2_bit_count == 9) {
            ps2_bit_count++;
        } else {
            if (data_now) {
                ps2_queue_byte(ps2_byte);
            }
            ps2_bit_count = 0;
        }
    }

    ps2_clock_last = clock_now;
}

static void ps2_service_timeout(void) {
    if (ps2_bit_count == 0) {
        ps2_idle_ticks = 0;
        return;
    }

    ps2_idle_ticks++;
    if (ps2_idle_ticks >= PS2_FRAME_TIMEOUT) {
        ps2_bit_count = 0;
        ps2_byte = 0;
        ps2_idle_ticks = 0;
    }
}

static void snes_poll(void) {
    unsigned char bit;
    unsigned int mask = 1;
    unsigned int state1 = 0;
    unsigned int state2 = 0;

    PORTA |= (unsigned char)(1 << SNES_LATCH_BIT);
    small_delay();
    PORTA &= (unsigned char)~(1 << SNES_LATCH_BIT);
    small_delay();

    for (bit = 0; bit < 16; bit++) {
        unsigned char pins = PINA;

        if ((pins & (1 << SNES_DATA1_BIT)) == 0) {
            state1 |= mask;
        }
        if ((pins & (1 << SNES_DATA2_BIT)) == 0) {
            state2 |= mask;
        }

        PORTA |= (unsigned char)(1 << SNES_CLOCK_BIT);
        small_delay();
        PORTA &= (unsigned char)~(1 << SNES_CLOCK_BIT);
        small_delay();
        mask = (unsigned int)(mask << 1);
    }

    if (state1 != snes_last_state[0]) {
        snes_last_state[0] = state1;
        (void)queue_push(ADAPT_MSG_SNES_STATE,
                         ADAPT_DEV_SNES1,
                         (unsigned char)state1,
                         (unsigned char)(state1 >> 8));
    }

    if (state2 != snes_last_state[1]) {
        snes_last_state[1] = state2;
        (void)queue_push(ADAPT_MSG_SNES_STATE,
                         ADAPT_DEV_SNES2,
                         (unsigned char)state2,
                         (unsigned char)(state2 >> 8));
    }
}

static void host_service(void) {
    unsigned char latch_now = (unsigned char)((PINB & (1 << HOST_LATCH_BIT)) != 0);
    unsigned char clock_now = (unsigned char)((PINB & (1 << HOST_CLOCK_BIT)) != 0);

    if (!host_latch_last && latch_now) {
        (void)queue_pop(&host_message);
        host_bit_index = 0;
        host_active = 1;
        host_set_data(host_message_bit(host_bit_index));
        host_update_ready();
    }

    if (host_active && !host_clock_last && clock_now) {
        host_bit_index++;
        if (host_bit_index < 32) {
            host_set_data(host_message_bit(host_bit_index));
        } else {
            host_active = 0;
            host_set_data(0);
        }
    }

    host_latch_last = latch_now;
    host_clock_last = clock_now;
}

int main(void) {
    unsigned char snes_counter = 0;

    hardware_init();

    while (1) {
        host_service();
        ps2_service_timeout();

        snes_counter++;
        if (snes_counter >= SNES_POLL_DIVIDER) {
            snes_counter = 0;
            snes_poll();
            host_update_ready();
        }
    }
}
