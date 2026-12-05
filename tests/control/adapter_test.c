#include <assert.h>
#include <stdio.h>
#include <string.h>
#define main adapter_main
#include "../../src/firmware/Input/input_adapter_attiny861.c"
#undef main

static adapter_message_t event;
#include "adapter_host.inc"
static void expect_empty_recovery(void) {
    assert(read_message(&event) && event.type==ADAPT_MSG_STATUS && event.value_lo==ADAPT_STATUS_INPUT_LOST);
    assert(read_message(&event) && event.type==ADAPT_MSG_MOUSE_BTN && !event.value_lo);
    assert(!read_message(&event));
}
static void host_transaction(void) {
    unsigned char bit,packet,tail;
    unsigned int ticks;
    unsigned char bytes[8]={ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,0xFD,4,
                           ADAPT_MSG_MOUSE_WHEEL,ADAPT_DEV_MOUSE,0xFF,0};
    PINB=0; hardware_init();
    assert(queue_push(bytes[0],bytes[1],bytes[2],bytes[3]));
    assert(queue_push(bytes[4],bytes[5],bytes[6],bytes[7]));
    for(packet=0;packet<2;++packet) {
        /* No foreground host_service calls: main may be busy with PS/2/SNES. */
        host_update_ready(); tail=queue_tail;
        host_pins(1<<HOST_LATCH_BIT); assert(host_active);
        assert(queue_tail==tail); /* ISR must not run queue/preparation work. */
        for(bit=0;bit<32;++bit) {
            assert(((PORTB>>HOST_DATA_BIT)&1)==((bytes[packet*4+(bit>>3)]>>(bit&7))&1));
            host_pins(PINB|(1<<HOST_CLOCK_BIT));
            host_pins(PINB&(unsigned char)~(1<<HOST_CLOCK_BIT));
        }
        /* Background work must wait for LATCH, even after the last clock. */
        assert(host_bit_index==32 && host_latch_last && host_active);
        host_pins(0); assert(!host_active && !host_latch_last);
    }
    assert(queue_is_empty());
    assert(queue_push(bytes[0],bytes[1],bytes[2],bytes[3]));
    assert(SREG&0x80); /* Foreground producer restores interrupt enable. */
    host_update_ready();
    host_pins(1<<HOST_LATCH_BIT);
    for(ticks=0;ticks<HOST_TRANSACTION_TIMEOUT;++ticks) host_service_timeout();
    assert(!host_active && !(PORTB&(1<<HOST_DATA_BIT)) && (SREG&0x80));
    host_pins(0);
    expect_empty_recovery(); /* Aborted packet now reports loss and replays state. */
    assert(queue_push(bytes[4],bytes[5],bytes[6],bytes[7]));
    host_update_ready();
    host_pins(1<<HOST_LATCH_BIT); assert(host_active); /* Recover after timeout. */
    host_pins(0); assert(!host_active);expect_empty_recovery();
    bytes[2]=3; bytes[3]=254;
    assert(mouse_emit(bytes[0],bytes[1],bytes[2],bytes[3]));
    host_update_ready(); assert(PORTB&(1<<HOST_READY_BIT));
    host_pins(1<<HOST_LATCH_BIT);
    for(bit=0;bit<32;++bit) {
        assert(((PORTB>>HOST_DATA_BIT)&1)==((bytes[bit>>3]>>(bit&7))&1));
        host_pins(PINB|(1<<HOST_CLOCK_BIT));
        host_pins(PINB&(unsigned char)~(1<<HOST_CLOCK_BIT));
    }
    host_pins(0); assert(!host_active && !mouse_pending_any());
}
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
    PINA|=0xC0; /* Physical idle levels seen by later host-edge interrupts. */
}
static void pop(unsigned char type, unsigned char lo, unsigned char hi) {
    assert(read_message(&event));
    if(event.type!=type || event.value_lo!=lo || event.value_hi!=hi) {
        printf("packet %02X/%02X/%02X expected %02X/%02X/%02X\n",event.type,event.value_lo,event.value_hi,type,lo,hi);
        fflush(stdout);
    }
    assert(event.type == type && event.value_lo == lo && event.value_hi == hi);
}
/* Model the documented client contract: INPUT_LOST clears held state, then
 * controller snapshots rebuild it. Exercise production polling/serialization,
 * with constant GPIO levels representing all buttons held or all released. */
static unsigned int snes_seen[SNES_PORTS];
static unsigned char snes_messages,loss_messages;
static void snes_drain(void) {
    unsigned char count=0,port;
    while(read_message(&event)) {
        assert(++count<64);
        if(event.type==ADAPT_MSG_STATUS && event.value_lo==ADAPT_STATUS_INPUT_LOST) {
            ++loss_messages;
            for(port=0;port<SNES_PORTS;++port) snes_seen[port]=0;
        } else if(event.type==ADAPT_MSG_SNES_STATE) {
            assert(event.device>=ADAPT_DEV_SNES1 && event.device<ADAPT_DEV_SNES1+SNES_PORTS);
            snes_seen[event.device-ADAPT_DEV_SNES1]=(unsigned int)event.value_lo|((unsigned int)event.value_hi<<8);
            ++snes_messages;
        }
    }
}
static void snes_fill(unsigned char count) {
    while(count--) assert(queue_push(ADAPT_MSG_KEY_CHAR,ADAPT_DEV_KEYBOARD,'k',0));
}
static void snes_queue_recovery(void) {
    unsigned char port;
    assert(!read_message(&event));
    PINA=0xFC; snes_poll(); snes_drain(); /* Startup recovery snapshots. */
    snes_messages=loss_messages=0;
    /* A rejected first press must stay pending instead of becoming cached. */
    snes_fill(QUEUE_SIZE-1); PINA=0xC0; snes_poll();
    assert(queue_overflow);
    for(port=0;port<SNES_PORTS;++port) assert(snes_last_state[port]==0);
    snes_drain(); assert(loss_messages==1 && !queue_overflow);
    snes_poll(); snes_drain(); assert(snes_messages==SNES_PORTS);
    for(port=0;port<SNES_PORTS;++port) assert(snes_seen[port]==0xFFFFU);
    snes_poll(); assert(!read_message(&event)); /* No duplicate steady state. */
    /* Loss elsewhere clears the client too: unchanged held ports must replay. */
    snes_fill(QUEUE_SIZE-1);
    assert(!queue_push(ADAPT_MSG_KEY_CHAR,ADAPT_DEV_KEYBOARD,'x',0));
    snes_drain(); assert(loss_messages==2);
    for(port=0;port<SNES_PORTS;++port) assert(snes_seen[port]==0);
    snes_poll(); snes_drain(); assert(snes_messages==2*SNES_PORTS);
    for(port=0;port<SNES_PORTS;++port) assert(snes_seen[port]==0xFFFFU);
    /* With one free entry, only the first port can publish its release. */
    snes_fill(QUEUE_SIZE-2); PINA=0xFC; snes_poll();
    assert(snes_last_state[0]==0 && queue_overflow);
    for(port=1;port<SNES_PORTS;++port) assert(snes_last_state[port]==0xFFFFU);
    snes_drain(); assert(loss_messages==3);
    /* Resync uses the latest pins, not a stale snapshot from the failed poll.
     * Alternate port states also check device identities and partial success. */
    PINA=0xD4; snes_poll(); snes_drain();
    for(port=0;port<SNES_PORTS;++port) assert(snes_seen[port]==(port&1?0xFFFFU:0));
    PINA=0xFC; snes_poll(); snes_drain();
    for(port=0;port<SNES_PORTS;++port) assert(!snes_seen[port] && !snes_last_state[port]);
    snes_poll(); assert(!read_message(&event) && !queue_overflow);
    puts("production SNES full-queue retry and loss-marker resync passed");
}
int main(void) {
    unsigned char i;
    unsigned int packets=0,n;
    long x=0,y=0,wheel=0;
    host_transaction();
    snes_queue_recovery();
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
    assert(!read_message(&event));
    mouse_enabled = 1; mouse.id = 3;
    ps2_process_mouse_byte(8); ps2_process_mouse_byte(0); ps2_process_mouse_byte(0);
    ps2_process_mouse_byte(0xFF); pop(ADAPT_MSG_MOUSE_WHEEL,0xFF,0);
    assert(event.device == ADAPT_DEV_MOUSE && !read_message(&event));
    for (i = 0; i < QUEUE_SIZE; ++i) (void)queue_push(ADAPT_MSG_KEY_DOWN,0,0x1C,0);
    assert(queue_overflow);
    assert(read_message(&event)); host_update_ready();
    assert(!queue_overflow);
    for (i = 0; i < QUEUE_SIZE - 2; ++i) assert(read_message(&event));
    pop(ADAPT_MSG_STATUS,ADAPT_STATUS_INPUT_LOST,0);
    pop(ADAPT_MSG_MOUSE_BTN,0,0);
    assert(!read_message(&event));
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
    assert(!read_message(&event));
    PINA = 0xC0; PCMSK0 = (1 << PCINT6); GIMSK = (1 << PCIE0) | (1 << PCIE1);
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
    assert(event.device == ADAPT_DEV_MOUSE && !read_message(&event));
    ps2_process_keyboard_byte(0x78); /* F11 defers while host is reading. */
    assert(mouse_retry_requested);
    mouse_service_retry(); assert(mouse_retry_requested); /* queued key down */
    pop(ADAPT_MSG_KEY_DOWN,0x78,0);
    host_active = 1; mouse_service_retry(); assert(mouse_retry_requested);
    host_active = 0;
    assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,1,0));
    mouse_service_retry(); assert(mouse_retry_requested);
    pop(ADAPT_MSG_MOUSE_MOVE,1,0);
    mouse_service_retry();
    assert(!mouse_retry_requested && mouse_tx_stage == 2);
    pop(ADAPT_MSG_STATUS,0xFC,0);
    for (i = 0; i < 10; ++i) assert(read_message(&event));
    assert(!read_message(&event));
    ps2_process_keyboard_byte(0xF0);ps2_process_keyboard_byte(0x07);pop(ADAPT_MSG_KEY_UP,0x07,0);
    ps2_process_keyboard_byte(0xF0);ps2_process_keyboard_byte(0x78);pop(ADAPT_MSG_KEY_UP,0x78,0);
    /* A busy host must not lose hundreds of relative reports to a 15-slot FIFO. */
    mouse_enabled=1; mouse.index=mouse.buttons=0; mouse.id=ATTINY_MOUSE_WHEEL?3:0;
    for(i=0;i<100;++i) {
        unsigned char repeat;
        for(repeat=0;repeat<3;++repeat) {
            ps2_process_mouse_byte(0x28); ps2_process_mouse_byte(3); ps2_process_mouse_byte(254);
#if ATTINY_MOUSE_WHEEL
            ps2_process_mouse_byte(255);
#endif
        }
    }
    assert(!queue_overflow && queue_is_empty());
    assert(queue_push(ADAPT_MSG_KEY_CHAR,0,'k',0));
    host_update_ready(); assert(PORTB&(1<<HOST_READY_BIT));
    assert(read_message(&event) && event.type==ADAPT_MSG_KEY_CHAR && event.value_lo=='k');
    while(read_message(&event)) {
        assert(event.device==ADAPT_DEV_MOUSE && ++packets<32);
        if(event.type==ADAPT_MSG_MOUSE_MOVE) {
            x+=event.value_lo&128?(int)event.value_lo-256:event.value_lo;
            y+=event.value_hi&128?(int)event.value_hi-256:event.value_hi;
        } else {
            assert(event.type==ADAPT_MSG_MOUSE_WHEEL);
            wheel+=event.value_lo&128?(int)event.value_lo-256:event.value_lo;
        }
    }
    assert(x==900 && y==-600 && wheel==(ATTINY_MOUSE_WHEEL?-300L:0L));
    host_update_ready(); assert(!(PORTB&(1<<HOST_READY_BIT)) && !queue_overflow);
    /* Preserve the 16-bit endpoints; a real accumulator overflow stays visible. */
    for(n=0;n<258;++n) assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,127,0));
    assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,1,0) && !queue_overflow);
    assert(mouse_pending[0]==32767);
    assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,1,0) && queue_overflow);
    host_update_ready(); pop(ADAPT_MSG_STATUS,ADAPT_STATUS_INPUT_LOST,0);
    x=0; while(read_message(&event)) {
        if(event.type==ADAPT_MSG_MOUSE_MOVE) x+=event.value_lo;
        else assert(event.type==ADAPT_MSG_MOUSE_BTN && !event.value_lo);
    }
    assert(x==32767 && !queue_overflow);
    for(n=0;n<256;++n) assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,128,0));
    assert(mouse_pending[0]==(-32767-1) && !queue_overflow);
    assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,128,0) && queue_overflow);
    host_update_ready(); pop(ADAPT_MSG_STATUS,ADAPT_STATUS_INPUT_LOST,0);
    x=0; while(read_message(&event)) {
        if(event.type==ADAPT_MSG_MOUSE_MOVE) x+=(int)event.value_lo-256;
        else assert(event.type==ADAPT_MSG_MOUSE_BTN && !event.value_lo);
    }
    assert(x==(-32767L-1) && !queue_overflow);
    puts("production adapter keyboard/wheel events passed"); return 0;
}
