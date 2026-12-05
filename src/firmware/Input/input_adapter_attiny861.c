#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>

#include "adapter_protocol.h"
#include "ps2_keymap_us.h"
#include "ps2_mouse.h"

/*
 * ATtiny861A input adapter firmware for the 20-pin x61 AVR family.
 *
 * Pin assignments for the 20-pin x61 family prototype board:
 *
 *   Host: PB0 latch in, PB1 clock in, PB2 data out, PB3 ready out
 *   Keyboard PS/2: PB4 clock, PB5 data, open-collector with pull-ups
 *   Mouse PS/2: PA6 clock, PA7 data, open-collector with pull-ups
 *   SNES: PA0 latch out, PA1 clock out, PA2..PA5 controller data inputs
 *
 * The host-facing protocol shifts each 32-bit message LSB-first. DATA is valid
 * immediately after LATCH rises; the adapter advances to the next bit on each
 * host CLOCK rising edge.
 */

#define HOST_LATCH_BIT 0
#define HOST_CLOCK_BIT 1
#define HOST_DATA_BIT  2
#define HOST_READY_BIT 3
#define PS2_KBD_CLOCK_BIT  4
#define PS2_KBD_DATA_BIT   5

#define SNES_LATCH_BIT 0
#define SNES_CLOCK_BIT 1
#define SNES_FIRST_DATA_BIT 2
#define PS2_MOUSE_CLOCK_BIT 6
#define PS2_MOUSE_DATA_BIT  7
#define SNES_PORTS 4

#define QUEUE_SIZE 16
#define PS2_RX_SIZE 8
#define PS2_PORTS 2
#define SNES_POLL_DIVIDER 120
#define PS2_FRAME_TIMEOUT 4000
#define PS2_WAIT_LIMIT 30000U
#define HOST_TRANSACTION_TIMEOUT 4000U

#define PS2_PORT_KEYBOARD 0
#define PS2_PORT_MOUSE    1

#ifndef ATTINY_MOUSE_WHEEL
#define ATTINY_MOUSE_WHEEL 1
#endif

static volatile adapter_message_t queue[QUEUE_SIZE];
static volatile unsigned char queue_head;
static volatile unsigned char queue_tail;
static volatile unsigned char queue_overflow;

static volatile unsigned char ps2_rx[PS2_PORTS][PS2_RX_SIZE];
static volatile unsigned char ps2_rx_head[PS2_PORTS];
static volatile unsigned char ps2_rx_tail[PS2_PORTS];
static volatile unsigned char ps2_clock_last[PS2_PORTS] = { 1, 1 };
static volatile unsigned char ps2_bit_count[PS2_PORTS];
static volatile unsigned char ps2_byte[PS2_PORTS];
static volatile unsigned char ps2_parity[PS2_PORTS],ps2_rx_error[PS2_PORTS];
static volatile unsigned int ps2_idle_ticks[PS2_PORTS];

static adapter_message_t host_message;
static volatile adapter_message_t host_prepared;
static volatile unsigned char host_prepared_ready,host_shift;
static volatile unsigned char host_bit_index;
static volatile unsigned char host_active;
static volatile unsigned char host_latch_last;
static volatile unsigned char host_clock_last;
static volatile unsigned int host_idle_ticks;
/* Relative reports survive a busy host without consuming FIFO entries. */
static volatile int mouse_pending[3];
static unsigned char mouse_last_motion;

static unsigned int snes_last_state[SNES_PORTS];
static unsigned char snes_resync_ports;
/* Current non-modifier key states, normal and E0 banks, matching the host ABI.
 * Replay is lazy after FIFO drain: it cannot overflow that FIFO or retype text. */
static unsigned char keyboard_held[64];
static unsigned char keyboard_replay_byte=64,keyboard_replay_bit,mouse_resync;
static unsigned char ps2_break_pending;
static unsigned char ps2_extended_pending;
static unsigned char ps2_shift_down;
static unsigned char ps2_ctrl_down;
static unsigned char ps2_caps_lock;
static unsigned char ps2_pause_index;
static const unsigned char ps2_pause_sequence[7] PROGMEM={0x14,0x77,0xE1,0xF0,0x14,0xF0,0x77};
static ps2_mouse_t mouse;
static unsigned char mouse_enabled;
static unsigned char mouse_retry_requested;
static unsigned char mouse_stream_bad;
static unsigned char mouse_last_command, mouse_last_reply, mouse_tx_stage;
static volatile unsigned int mouse_rx_count, mouse_clock_count;
static volatile unsigned char mouse_last_rx;

static void mouse_report(void);

static unsigned char queue_next(unsigned char index) {
    index++;
    if (index >= QUEUE_SIZE) {
        index = 0;
    }
    return index;
}

static unsigned char rx_next(unsigned char index) {
    index++;
    if (index >= PS2_RX_SIZE) {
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
    unsigned char next;
    next = queue_next(queue_head);

    if (next == queue_tail) {
        queue_overflow = 1;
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

/* Motion and FIFO state are foreground-owned; the ISR reads prepared bytes only. */
static unsigned char mouse_pending_any(void) {
    return (unsigned char)(mouse_pending[0] || mouse_pending[1] || mouse_pending[2]);
}
static void keyboard_forget_state(void) {
    unsigned char i;
    for(i=0;i<sizeof keyboard_held;++i) keyboard_held[i]=0;
    keyboard_replay_byte=64; keyboard_replay_bit=0;
    ps2_break_pending=ps2_extended_pending=ps2_pause_index=ps2_shift_down=ps2_ctrl_down=0;
    ps2_caps_lock&=1; /* Preserve known lock toggle, forget the physical hold. */
}
static void keyboard_mark(unsigned char value,unsigned char extended,unsigned char down) {
    unsigned char index=(value>>3)+(extended?32:0),mask=1<<(value&7);
    if(down) keyboard_held[index]|=mask; else keyboard_held[index]&=(unsigned char)~mask;
}
static unsigned char keyboard_snapshot(adapter_message_t* message) {
    while(keyboard_replay_byte<sizeof keyboard_held) {
        unsigned char index=keyboard_replay_byte,bit=keyboard_replay_bit;
        unsigned char held=keyboard_held[index];
        if(!held) {++keyboard_replay_byte;keyboard_replay_bit=0;continue;}
        if(++keyboard_replay_bit==8) {keyboard_replay_bit=0;++keyboard_replay_byte;}
        if(held&(1<<bit)) {
            message->type=ADAPT_MSG_KEY_DOWN;message->device=ADAPT_DEV_KEYBOARD;
            message->value_lo=((index&31)<<3)|bit;message->value_hi=index>>5;
            return 1;
        }
    }
    return 0;
}
static void mouse_forget_state(void) {
    mouse.index=mouse.buttons=mouse.observed_buttons=0;
    mouse_stream_bad=mouse_retry_requested=1;
    mouse_pending[0]=mouse_pending[1]=mouse_pending[2]=0;
}
static void mouse_accumulate(unsigned char axis,unsigned char byte) {
    int delta=byte&128?(int)byte-256:byte;
    int old=mouse_pending[axis];
    if(delta>0 && old>32767-delta) { mouse_pending[axis]=32767; queue_overflow=1; }
    else if(delta<0 && old<(-32767-1)-delta) { mouse_pending[axis]=(-32767-1); queue_overflow=1; }
    else mouse_pending[axis]=old+delta;
}
static unsigned char mouse_emit(unsigned char type,unsigned char device,
                                unsigned char lo,unsigned char hi) {
    if(type==ADAPT_MSG_STATUS && device==ADAPT_DEV_MOUSE && lo==0xAA) {
        /* A device self-test means it reverted to defaults (possibly 3-byte
         * packets). Stop decoding until negotiation re-establishes packet size. */
        mouse_forget_state();queue_overflow=1;
    }
    if(device!=ADAPT_DEV_MOUSE ||
       (type!=ADAPT_MSG_MOUSE_MOVE && type!=ADAPT_MSG_MOUSE_WHEEL))
        return queue_push(type,device,lo,hi);
    if(type==ADAPT_MSG_MOUSE_MOVE) {
        mouse_accumulate(0,lo); mouse_accumulate(1,hi);
    } else mouse_accumulate(2,lo);
    return 1;
}
static unsigned char mouse_take(unsigned char axis) {
    int delta=mouse_pending[axis];
    if(delta>127) delta=127; else if(delta< -128) delta= -128;
    mouse_pending[axis]-=delta; return (unsigned char)delta;
}
static unsigned char host_next_message(adapter_message_t* message) {
    unsigned char found=queue_pop(message);
    if(!found && mouse_resync) {
        message->type=ADAPT_MSG_MOUSE_BTN;message->device=ADAPT_DEV_MOUSE;
        message->value_lo=mouse.buttons=mouse.observed_buttons;message->value_hi=0;
        mouse_resync=0;found=1;
    }
    if(!found) found=keyboard_snapshot(message);
    if(!found && mouse_pending_any()) {
        message->device=ADAPT_DEV_MOUSE;
        if(mouse_pending[2] && (mouse_last_motion || (!mouse_pending[0] && !mouse_pending[1]))) {
            message->type=ADAPT_MSG_MOUSE_WHEEL;
            message->value_lo=mouse_take(2); message->value_hi=0;
            mouse_last_motion=0;
        } else {
            message->type=ADAPT_MSG_MOUSE_MOVE;
            message->value_lo=mouse_take(0); message->value_hi=mouse_take(1);
            mouse_last_motion=1;
        }
        found=1;
    }
    return found;
}

static void ps2_rx_push(unsigned char port, unsigned char value) {
    unsigned char next = rx_next(ps2_rx_head[port]);

    if (port == PS2_PORT_MOUSE) {
        ++mouse_rx_count;
        mouse_last_rx = value;
    }

    if (next != ps2_rx_tail[port]) {
        ps2_rx[port][ps2_rx_head[port]] = value;
        ps2_rx_head[port] = next;
    } else {
        ps2_rx_error[port]|=8;
    }
}

static unsigned char ps2_rx_pop(unsigned char port, unsigned char* value) {
    unsigned char sreg;

    sreg = SREG;
    cli();
    if(ps2_rx_error[port]) { SREG=sreg; return 0; }
    if (ps2_rx_tail[port] == ps2_rx_head[port]) {
        SREG = sreg;
        return 0;
    }

    *value = ps2_rx[port][ps2_rx_tail[port]];
    ps2_rx_tail[port] = rx_next(ps2_rx_tail[port]);
    SREG = sreg;
    return 1;
}

static void small_delay(void) {
    volatile unsigned char i;

    for (i = 0; i < 8; i++) {
    }
}

static void ps2_delay(void) {
    volatile unsigned char i;

    for (i = 0; i < 24; i++) {
    }
}

static void host_set_data(unsigned char high) {
    if (high) {
        PORTB |= (unsigned char)(1 << HOST_DATA_BIT);
    } else {
        PORTB &= (unsigned char)~(1 << HOST_DATA_BIT);
    }
}

static void host_update_ready(void) {
    unsigned char saved=SREG,lost;
    adapter_message_t next;
    cli(); lost=queue_overflow; queue_overflow=0; SREG=saved;
    if(lost) {
        if(!queue_push(ADAPT_MSG_STATUS,ADAPT_DEV_KEYBOARD,ADAPT_STATUS_INPUT_LOST,0))
            queue_overflow=1;
        else {
            /* Clients clear held state on loss. Replay all ports after this
             * queued marker, including unchanged holds and released ports. */
            snes_resync_ports=(1U<<SNES_PORTS)-1U;
            mouse_resync=1;keyboard_replay_byte=keyboard_replay_bit=0;
        }
    }
    if(!host_prepared_ready && host_next_message(&next)) {
        saved=SREG; cli();
        host_prepared=next; host_prepared_ready=1;
        PORTB|=(unsigned char)(1<<HOST_READY_BIT);
        SREG=saved;
    }
}

static void ps2_clock_release(unsigned char port) {
    if (port == PS2_PORT_KEYBOARD) {
        DDRB &= (unsigned char)~(1 << PS2_KBD_CLOCK_BIT);
        PORTB |= (unsigned char)(1 << PS2_KBD_CLOCK_BIT);
    } else {
        DDRA &= (unsigned char)~(1 << PS2_MOUSE_CLOCK_BIT);
        PORTA |= (unsigned char)(1 << PS2_MOUSE_CLOCK_BIT);
    }
}

static void ps2_data_release(unsigned char port) {
    if (port == PS2_PORT_KEYBOARD) {
        DDRB &= (unsigned char)~(1 << PS2_KBD_DATA_BIT);
        PORTB |= (unsigned char)(1 << PS2_KBD_DATA_BIT);
    } else {
        DDRA &= (unsigned char)~(1 << PS2_MOUSE_DATA_BIT);
        PORTA |= (unsigned char)(1 << PS2_MOUSE_DATA_BIT);
    }
}

static void ps2_clock_low(unsigned char port) {
    if (port == PS2_PORT_KEYBOARD) {
        PORTB &= (unsigned char)~(1 << PS2_KBD_CLOCK_BIT);
        DDRB |= (unsigned char)(1 << PS2_KBD_CLOCK_BIT);
    } else {
        PORTA &= (unsigned char)~(1 << PS2_MOUSE_CLOCK_BIT);
        DDRA |= (unsigned char)(1 << PS2_MOUSE_CLOCK_BIT);
    }
}

static void ps2_data_low(unsigned char port) {
    if (port == PS2_PORT_KEYBOARD) {
        PORTB &= (unsigned char)~(1 << PS2_KBD_DATA_BIT);
        DDRB |= (unsigned char)(1 << PS2_KBD_DATA_BIT);
    } else {
        PORTA &= (unsigned char)~(1 << PS2_MOUSE_DATA_BIT);
        DDRA |= (unsigned char)(1 << PS2_MOUSE_DATA_BIT);
    }
}

static unsigned char ps2_clock_is_high(unsigned char port) {
    if (port == PS2_PORT_KEYBOARD) {
        return (unsigned char)((PINB & (1 << PS2_KBD_CLOCK_BIT)) != 0);
    }
    return (unsigned char)((PINA & (1 << PS2_MOUSE_CLOCK_BIT)) != 0);
}

static unsigned char ps2_data_is_high(unsigned char port) {
    if (port == PS2_PORT_KEYBOARD) {
        return (unsigned char)((PINB & (1 << PS2_KBD_DATA_BIT)) != 0);
    }
    return (unsigned char)((PINA & (1 << PS2_MOUSE_DATA_BIT)) != 0);
}

static unsigned char ps2_wait_clock(unsigned char port, unsigned char high) {
    unsigned int wait;

    for (wait = 0; wait < PS2_WAIT_LIMIT; wait++) {
        if (ps2_clock_is_high(port) == high) {
            return 1;
        }
    }
    return 0;
}

static unsigned char ps2_wait_idle(unsigned char port) {
    unsigned int wait;

    for (wait = 0; wait < PS2_WAIT_LIMIT; wait++) {
        if (ps2_clock_is_high(port) && ps2_data_is_high(port)) {
            return 1;
        }
    }
    return 0;
}

static unsigned char ps2_send_byte(unsigned char port, unsigned char value) {
    unsigned char bit;
    unsigned char parity = 1;
    unsigned char ack = 0;
    unsigned char sreg = SREG;
    unsigned char interrupt_mask = GIMSK;

    cli();
    GIMSK &= (unsigned char)~((1 << PCIE0) | (1 << PCIE1));

    ps2_clock_release(port);
    ps2_data_release(port);
    if (port == PS2_PORT_MOUSE) mouse_tx_stage = 1;
    if (!ps2_wait_idle(port)) {
        goto done;
    }

    ps2_clock_low(port);
    for (bit = 0; bit < 80; bit++) {
        ps2_delay();
    }
    ps2_data_low(port);
    ps2_clock_release(port);

    /* The device samples host data on rising edges. Set each bit during the
     * preceding low phase, starting with bit zero on the first falling edge.
     * Waiting through a whole initial clock shifted the command by one bit. */
    for (bit = 0; bit < 8; bit++) {
        if (port == PS2_PORT_MOUSE) mouse_tx_stage = bit ? 3 : 2;
        if (!ps2_wait_clock(port, 0)) goto done;
        if ((value & (1 << bit)) != 0) {
            ps2_data_release(port);
            parity ^= 1;
        } else {
            ps2_data_low(port);
        }
        if (!ps2_wait_clock(port, 1)) {
            goto done;
        }
    }

    if (port == PS2_PORT_MOUSE) mouse_tx_stage = 4;
    if (!ps2_wait_clock(port, 0)) goto done;
    if (parity) {
        ps2_data_release(port);
    } else {
        ps2_data_low(port);
    }
    if (!ps2_wait_clock(port, 1)) {
        goto done;
    }

    if (port == PS2_PORT_MOUSE) mouse_tx_stage = 5;
    if (!ps2_wait_clock(port, 0)) goto done;
    ps2_data_release(port);
    if (!ps2_wait_clock(port, 1)) {
        goto done;
    }
    if (port == PS2_PORT_MOUSE) mouse_tx_stage = 6;
    if (!ps2_wait_clock(port, 0)) {
        goto done;
    }
    ack = (unsigned char)(!ps2_data_is_high(port));
    if (port == PS2_PORT_MOUSE) mouse_tx_stage = ack ? 0 : 7;
    if (ack) {
        /* Hand RX back at ACK-low. Its following rising edge updates history,
         * then the response's first falling edge is a real start bit. Do not
         * wait for another pulse or clear a pending response edge afterward. */
        ps2_bit_count[port] = 0;
        ps2_byte[port] = 0;
        ps2_idle_ticks[port] = 0;
        ps2_clock_last[port] = 0;
        GIFR |= (unsigned char)(1 << PCIF);
        GIMSK = interrupt_mask;
        SREG = sreg;
        return 1;
    }

done:
    ps2_clock_release(port);
    ps2_data_release(port);
    ps2_bit_count[port] = 0;
    ps2_byte[port] = 0;
    ps2_idle_ticks[port] = 0;
    ps2_clock_last[port] = (unsigned char)ps2_clock_is_high(port);
    GIFR |= (unsigned char)(1 << PCIF);
    GIMSK = interrupt_mask;
    SREG = sreg;
    return ack;
}

static unsigned char ps2_rx_pop_wait(unsigned char port, unsigned char* value) {
    unsigned int wait;

    for (wait = 0; wait < PS2_WAIT_LIMIT; wait++) {
        if (ps2_rx_pop(port, value)) {
            return 1;
        }
    }
    return 0;
}

static void ps2_clear_rx(unsigned char port) {
    unsigned char saved=SREG;
    cli(); ps2_rx_tail[port]=ps2_rx_head[port]; ps2_rx_error[port]=0; SREG=saved;
}

static void hardware_init(void) {
    unsigned char snes_data_mask;

    CLKPR = (unsigned char)(1 << CLKPCE);
    CLKPR = 0;

    snes_data_mask = (unsigned char)((1 << (SNES_FIRST_DATA_BIT + 0)) |
                                     (1 << (SNES_FIRST_DATA_BIT + 1)) |
                                     (1 << (SNES_FIRST_DATA_BIT + 2)) |
                                     (1 << (SNES_FIRST_DATA_BIT + 3)));

    DDRA |= (unsigned char)((1 << SNES_LATCH_BIT) | (1 << SNES_CLOCK_BIT));
    DDRA &= (unsigned char)~snes_data_mask;
    PORTA |= snes_data_mask;
    PORTA &= (unsigned char)~((1 << SNES_LATCH_BIT) | (1 << SNES_CLOCK_BIT));

    DDRB &= (unsigned char)~((1 << HOST_LATCH_BIT) | (1 << HOST_CLOCK_BIT));
    DDRB |= (unsigned char)((1 << HOST_DATA_BIT) | (1 << HOST_READY_BIT));
    PORTB |= (unsigned char)((1 << HOST_LATCH_BIT) | (1 << HOST_CLOCK_BIT));
    PORTB &= (unsigned char)~((1 << HOST_DATA_BIT) | (1 << HOST_READY_BIT));
    host_active = 0;
    host_prepared_ready=host_shift=0;
    host_bit_index = 0;
    host_idle_ticks = 0;
    host_latch_last =
        (unsigned char)((PINB & (1 << HOST_LATCH_BIT)) != 0);
    host_clock_last =
        (unsigned char)((PINB & (1 << HOST_CLOCK_BIT)) != 0);
    ps2_clock_release(PS2_PORT_KEYBOARD);
    ps2_data_release(PS2_PORT_KEYBOARD);
    ps2_clock_release(PS2_PORT_MOUSE);
    ps2_data_release(PS2_PORT_MOUSE);

    ps2_clock_last[PS2_PORT_KEYBOARD] =
        (unsigned char)ps2_clock_is_high(PS2_PORT_KEYBOARD);
    ps2_clock_last[PS2_PORT_MOUSE] =
        (unsigned char)ps2_clock_is_high(PS2_PORT_MOUSE);
    PCMSK0 |= (unsigned char)(1 << PCINT6);
    /* PB0/PB1 are PCINT8/9. Host edges must not wait for foreground work. */
    PCMSK1 |= (unsigned char)((1 << HOST_LATCH_BIT) | (1 << HOST_CLOCK_BIT) |
                              (1 << PCINT12));
    GIFR |= (unsigned char)(1 << PCIF);
#ifdef PCIF0
    GIFR |= (unsigned char)(1 << PCIF0);
#endif
#ifdef PCIF1
    GIFR |= (unsigned char)(1 << PCIF1);
#endif
    GIMSK |= (unsigned char)((1 << PCIE0) | (1 << PCIE1));
    sei();
}

static void ps2_queue_key_down(unsigned char value) {
    unsigned char ch;
    unsigned char navigation;
    unsigned char extended = ps2_extended_pending;

    ps2_extended_pending = 0;

    if (value == 0x12 || value == 0x59) {
        /* E0 12 is PrintScreen's fake Shift; real sides remain independent. */
        if(!extended) ps2_shift_down |= value==0x59?2:1;
        return;
    }
    if (value == 0x14) {
        ps2_ctrl_down |= extended?2:1;
        return;
    }
    if (!extended && value == 0x58) {
        if(!(ps2_caps_lock&2)) ps2_caps_lock^=1;
        ps2_caps_lock|=2; /* Typematic make codes must not retoggle Caps Lock. */
        return;
    }

    keyboard_mark(value,extended,1);
    (void)queue_push(ADAPT_MSG_KEY_DOWN, ADAPT_DEV_KEYBOARD, value, extended);
    if (!extended && value == 0x07) { /* F12: repeatable mouse diagnostics. */
        mouse_report();
        return;
    }
    if (!extended && value == 0x78) { /* F11: retry only when host queue drains. */
        mouse_retry_requested = 1;
        return;
    }
    navigation = ps2_keymap_us_navigation_set2(value, extended);
    if (navigation != 0) {
        (void)queue_push(ADAPT_MSG_KEY_NAV, ADAPT_DEV_KEYBOARD, navigation, 0);
        return;
    }

    ch = ps2_keymap_us_translate_set2(value,
                                      extended,
                                      ps2_shift_down!=0,
                                      ps2_ctrl_down!=0,
                                      ps2_caps_lock&1);
    if (ch != 0) {
        (void)queue_push(ADAPT_MSG_KEY_CHAR, ADAPT_DEV_KEYBOARD, ch, 0);
    }
}

static void ps2_queue_key_up(unsigned char value) {
    unsigned char extended = ps2_extended_pending;

    ps2_extended_pending = 0;

    if (value == 0x12 || value == 0x59) {
        if(!extended) ps2_shift_down &= (unsigned char)~(value==0x59?2:1);
        return;
    }
    if (value == 0x14) {
        ps2_ctrl_down &= (unsigned char)~(extended?2:1);
        return;
    }
    if (!extended && value == 0x58) {
        ps2_caps_lock&=1;
        return;
    }

    keyboard_mark(value,extended,0);
    (void)queue_push(ADAPT_MSG_KEY_UP, ADAPT_DEV_KEYBOARD, value, extended);
}

static void ps2_process_keyboard_byte(unsigned char value) {
    /* Set-2 Pause is an E1 sequence with no break event. Consume its framing
     * without exposing synthetic Ctrl/NumLock; a mismatch resumes at this byte.
     * See the protocol references in README.md; no upstream driver is copied. */
    if(ps2_pause_index) {
        if(value==pgm_read_byte(&ps2_pause_sequence[ps2_pause_index-1])) {
            if(++ps2_pause_index==8) ps2_pause_index=0;
            return;
        }
        keyboard_forget_state();queue_overflow=1;
    }
    if(value==0xE1) {
        ps2_pause_index=1;ps2_break_pending=ps2_extended_pending=0;return;
    }
    if(value==0xAA || value==0 || value==0xFF) {
        keyboard_forget_state();queue_overflow=1;
        if(value==0xAA) ps2_caps_lock=0;
        (void)queue_push(ADAPT_MSG_STATUS,ADAPT_DEV_KEYBOARD,value,0);return;
    }
    if (value == 0xFA || value == 0xFE || value == 0xFC) {
        (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_KEYBOARD, value, 0);
        return;
    }

    if (value == 0xF0) {
        ps2_break_pending = 1;
        return;
    }
    if (value == 0xE0) {
        ps2_extended_pending = 1;
        return;
    }

    if (ps2_break_pending) {
        ps2_break_pending = 0;
        ps2_queue_key_up(value);
    } else {
        /* Set-2 releases use F0; high-bit make codes (F7=83) stay intact. */
        ps2_queue_key_down(value);
    }
}

static void ps2_process_mouse_byte(unsigned char value) {
    if(mouse_stream_bad) return;
#if ATTINY_MOUSE_WHEEL
    if (mouse_enabled) ps2_mouse_byte(&mouse, value, mouse_emit);
#else
    /* A missed startup FA reply does not invalidate subsequent standard
     * packets. The parser still requires a header and all three bytes. */
    ps2_mouse_byte(&mouse, value, mouse_emit);
#endif
}

static void ps2_process_rx(void) {
    unsigned char value,port,bad,saved;
    for(port=0;port<PS2_PORTS;++port) {
        for(;;) {
            saved=SREG; cli(); bad=ps2_rx_error[port];
            if(bad) { ps2_rx_error[port]=0; ps2_rx_tail[port]=ps2_rx_head[port]; }
            SREG=saved;
            if(bad) {
                if(port==PS2_PORT_MOUSE) {
                    mouse_forget_state();
                } else keyboard_forget_state();
                (void)queue_push(ADAPT_MSG_STATUS,port==PS2_PORT_MOUSE?ADAPT_DEV_MOUSE:ADAPT_DEV_KEYBOARD,
                                ADAPT_STATUS_PS2_RX_ERROR,bad);
                queue_overflow=1;
            }
            if(!ps2_rx_pop(port,&value)) { if(ps2_rx_error[port]) continue; break; }
            if(port==PS2_PORT_MOUSE) ps2_process_mouse_byte(value);
            else ps2_process_keyboard_byte(value);
        }
    }
}

static void ps2_init_keyboard(void) {
    unsigned char value;

    ps2_clear_rx(PS2_PORT_KEYBOARD);
    if (ps2_send_byte(PS2_PORT_KEYBOARD, 0xF3)) {
        (void)ps2_rx_pop_wait(PS2_PORT_KEYBOARD, &value);
        if (ps2_send_byte(PS2_PORT_KEYBOARD, 0x00)) {
            (void)ps2_rx_pop_wait(PS2_PORT_KEYBOARD, &value);
        }
    }

    if (ps2_send_byte(PS2_PORT_KEYBOARD, 0xF4) &&
        ps2_rx_pop_wait(PS2_PORT_KEYBOARD, &value)) {
        (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_KEYBOARD, value, 0);
    }
}

static unsigned char mouse_command(unsigned char command) {
    unsigned char reply, attempt;
    mouse_last_command = command;
    mouse_last_reply = 0;
    for (attempt = 0; attempt < 3; ++attempt) {
        if (!ps2_send_byte(PS2_PORT_MOUSE, command)) return 0;
        if (!ps2_rx_pop_wait(PS2_PORT_MOUSE, &reply)) { mouse_tx_stage = 8; return 0; }
        mouse_last_reply = reply;
        if (reply == 0xFA) return 1;
        if (reply != 0xFE) { mouse_tx_stage = 9; return 0; }
    }
    mouse_tx_stage = 10;
    return 0;
}

static void mouse_report(void) {
    unsigned char saved = SREG;
    unsigned char flags = mouse_enabled ? 1 : 0;
    unsigned int received, clocks;
#if ATTINY_MOUSE_WHEEL
    flags |= 2;
#endif
    if (ps2_clock_is_high(PS2_PORT_MOUSE)) flags |= 4;
    if (ps2_data_is_high(PS2_PORT_MOUSE)) flags |= 8;
    if ((PCMSK0 & (1 << PCINT6)) && (GIMSK & (1 << PCIE0))) flags |= 16;
    cli();
    received = mouse_rx_count;
    clocks = mouse_clock_count;
    SREG = saved;
    /* Existing INPUT WATCH prints these status messages as $value/tag. Ten
     * reports plus F12 down/up fit the normal 15-message usable queue. */
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD0, flags);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD1, mouse_last_command);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD2, mouse_last_reply);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD3, mouse_tx_stage);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD4, (unsigned char)received);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD5, (unsigned char)(received >> 8));
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD6, (unsigned char)clocks);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD7, (unsigned char)(clocks >> 8));
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD8, mouse_last_rx);
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE, 0xD9, mouse.id);
}

#if ATTINY_MOUSE_WHEEL
static unsigned char mouse_read(unsigned char* value) {
    return ps2_rx_pop_wait(PS2_PORT_MOUSE, value);
}
#endif

static void ps2_init_mouse(void) {
    ps2_clear_rx(PS2_PORT_MOUSE);
#if ATTINY_MOUSE_WHEEL
    mouse_enabled = ps2_mouse_init(&mouse, mouse_command, mouse_read);
#else
    mouse_enabled = ps2_mouse_init_standard(&mouse, mouse_command);
#endif
    if(mouse_enabled) mouse_stream_bad=0;
#if !ATTINY_MOUSE_WHEEL
    mouse_stream_bad=0;
#endif
    (void)queue_push(ADAPT_MSG_STATUS, ADAPT_DEV_MOUSE,
        mouse_enabled ? 0xFA : 0xFC, mouse.id);
}

static void mouse_service_retry(void) {
    unsigned char saved=SREG;
    if(!mouse_retry_requested || !queue_is_empty() || mouse_pending_any()) return;
    cli();
    if (host_active || host_prepared_ready) {
        SREG=saved; return;
    }
    mouse_retry_requested = 0;
    SREG=saved;
    ps2_init_mouse();
    mouse_report();
    host_update_ready();
}

static void ps2_sample_port(unsigned char port,
                            unsigned char clock_now,
                            unsigned char data_now) {
    if (ps2_clock_last[port] && !clock_now) {
        if (port == PS2_PORT_MOUSE) ++mouse_clock_count;
        ps2_idle_ticks[port] = 0;

        if (ps2_bit_count[port] == 0) {
            if (!data_now) {
                ps2_byte[port] = 0;
                ps2_parity[port] = 0;
                ps2_bit_count[port] = 1;
            }
        } else if (ps2_bit_count[port] <= 8) {
            ps2_byte[port]=(unsigned char)((ps2_byte[port]>>1)|(data_now?128:0));
            ps2_parity[port]^=data_now;
            ps2_bit_count[port]++;
        } else if (ps2_bit_count[port] == 9) {
            ps2_parity[port]^=data_now;
            ps2_bit_count[port]++;
        } else {
            if (data_now && ps2_parity[port]==1) {
                ps2_rx_push(port, ps2_byte[port]);
            } else {
                ps2_rx_error[port]|=data_now?1:2;
            }
            ps2_bit_count[port] = 0;
        }
    }

    ps2_clock_last[port] = clock_now;
}

static void host_service(unsigned char pins_b);
ISR(PCINT_vect) {
    unsigned char pins_a = PINA;
    unsigned char pins_b = PINB;

    host_service(pins_b);
    ps2_sample_port(PS2_PORT_KEYBOARD,
                    (unsigned char)((pins_b & (1 << PS2_KBD_CLOCK_BIT)) != 0),
                    (unsigned char)((pins_b & (1 << PS2_KBD_DATA_BIT)) != 0));
    ps2_sample_port(PS2_PORT_MOUSE,
                    (unsigned char)((pins_a & (1 << PS2_MOUSE_CLOCK_BIT)) != 0),
                    (unsigned char)((pins_a & (1 << PS2_MOUSE_DATA_BIT)) != 0));
}

static void host_service(unsigned char pins_b) {
    unsigned char latch_now = (unsigned char)((pins_b & (1 << HOST_LATCH_BIT)) != 0);
    unsigned char clock_now = (unsigned char)((pins_b & (1 << HOST_CLOCK_BIT)) != 0);

    if (!host_latch_last && latch_now) {
        if(host_prepared_ready) { host_message=host_prepared; host_prepared_ready=0; }
        else host_message.type=host_message.device=host_message.value_lo=host_message.value_hi=0;
        PORTB&=(unsigned char)~(1<<HOST_READY_BIT);
        host_bit_index = 0;
        host_active = 1;
        host_idle_ticks = 0;
        host_shift=host_message.type; host_set_data(host_shift&1);
    }

    if (host_active) {
        if (host_latch_last && !latch_now) {
            if(host_bit_index<32 && host_message.type!=ADAPT_MSG_NONE) queue_overflow=1;
            host_active = 0;
            host_set_data(0);
        } else if (!host_clock_last && clock_now) {
            host_idle_ticks = 0;
            host_bit_index++;
            if (host_bit_index < 32) {
                if(host_bit_index==8) host_shift=host_message.device;
                else if(host_bit_index==16) host_shift=host_message.value_lo;
                else if(host_bit_index==24) host_shift=host_message.value_hi;
                else host_shift>>=1;
                host_set_data(host_shift&1);
            } else {
                /* Shifting is done, but the transaction owns the host until
                 * LATCH falls. Otherwise SNES polling can hide its low edge
                 * and the next rising edge in a back-to-back read. */
                host_set_data(0);
            }
        }
    }

    host_latch_last = latch_now;
    host_clock_last = clock_now;
}

static void host_service_timeout(void) {
    unsigned char saved=SREG;
    cli();
    if(host_active && ++host_idle_ticks>=HOST_TRANSACTION_TIMEOUT) {
        if(host_bit_index<32 && host_message.type!=ADAPT_MSG_NONE) queue_overflow=1;
        host_active=0; host_idle_ticks=0; host_set_data(0);
    }
    SREG=saved;
}

static void ps2_service_timeout(void) {
    unsigned char port;
    unsigned char saved;

    for (port = 0; port < PS2_PORTS; port++) {
        saved=SREG; cli();
        if (ps2_bit_count[port] == 0) {
            ps2_idle_ticks[port] = 0;
        } else {
            ps2_idle_ticks[port]++;
            if (ps2_idle_ticks[port] >= PS2_FRAME_TIMEOUT) {
                ps2_bit_count[port] = 0;
                ps2_byte[port] = 0;
                ps2_idle_ticks[port] = 0;
                ps2_rx_error[port]|=4;
            }
        }
        SREG=saved;
    }
}

static void snes_poll(void) {
    unsigned char bit;
    unsigned char port;
    unsigned char port_mask=1;
    unsigned int mask = 1;
    unsigned int state[SNES_PORTS] = { 0, 0, 0, 0 };

    PORTA |= (unsigned char)(1 << SNES_LATCH_BIT);
    small_delay();
    PORTA &= (unsigned char)~(1 << SNES_LATCH_BIT);
    small_delay();

    for (bit = 0; bit < 16; bit++) {
        unsigned char pins = PINA;

        for (port = 0; port < SNES_PORTS; port++) {
            if ((pins & (1 << (SNES_FIRST_DATA_BIT + port))) == 0) {
                state[port] |= mask;
            }
        }

        PORTA |= (unsigned char)(1 << SNES_CLOCK_BIT);
        small_delay();
        PORTA &= (unsigned char)~(1 << SNES_CLOCK_BIT);
        small_delay();
        mask = (unsigned int)(mask << 1);
    }

    for (port = 0; port < SNES_PORTS; port++) {
        if (state[port] != snes_last_state[port] || (snes_resync_ports & port_mask)) {
            if (queue_push(ADAPT_MSG_SNES_STATE,
                             (unsigned char)(ADAPT_DEV_SNES1 + port),
                             (unsigned char)state[port],
                             (unsigned char)(state[port] >> 8))) {
                /* A full FIFO must not make an undelivered state look sent. */
                snes_last_state[port] = state[port];
                snes_resync_ports &= (unsigned char)~port_mask;
            }
        }
        port_mask <<= 1;
    }
}

int main(void) {
    unsigned char snes_counter = 0;

    hardware_init();
    ps2_init_keyboard();
    ps2_init_mouse();

    while (1) {
        host_service_timeout();
        ps2_service_timeout();
        ps2_process_rx();
        host_update_ready();

        mouse_service_retry();

        snes_counter++;
        if (!host_active && snes_counter >= SNES_POLL_DIVIDER) {
            snes_counter = 0;
            snes_poll();
            host_update_ready();
        }
    }
}
