#include <assert.h>
#include <stdio.h>
#define main adapter_main
#include "../../src/firmware/Input/input_adapter_attiny861.c"
#undef main
static void frame(unsigned char port,unsigned char value,unsigned char bad_parity,unsigned char bad_stop) {
    unsigned char bit,data,parity=1;
    ps2_sample_port(port,1,1); ps2_sample_port(port,0,0);
    for(bit=0;bit<8;++bit) {
        data=(value>>bit)&1; parity^=data;
        ps2_sample_port(port,1,data); ps2_sample_port(port,0,data);
    }
    parity^=bad_parity;
    ps2_sample_port(port,1,parity); ps2_sample_port(port,0,parity);
    ps2_sample_port(port,1,!bad_stop); ps2_sample_port(port,0,!bad_stop);
    ps2_sample_port(port,1,1);
}
static unsigned char host_bits;
static unsigned char host_bytes[4]={ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,0x34,0x12};
static void irq(void) {
    unsigned char saved=SREG; cli(); PCINT_vect(); assert(!(SREG&0x80)); SREG=saved;
}
static void mouse_edge(unsigned char clock,unsigned char data) {
    PINA=(unsigned char)((PINA&0x3F)|(clock?0x40:0)|(data?0x80:0)); irq();
    if(!clock && host_bits<32) {
        assert(((PORTB>>HOST_DATA_BIT)&1)==((host_bytes[host_bits>>3]>>(host_bits&7))&1));
        PINB|=(1<<HOST_CLOCK_BIT); irq();
        PINB&=(unsigned char)~(1<<HOST_CLOCK_BIT); irq(); ++host_bits;
    }
}
static void mixed_byte(unsigned char value) {
    unsigned char bit,data,parity=1;
    mouse_edge(1,1); mouse_edge(0,0);
    for(bit=0;bit<8;++bit) {
        data=(value>>bit)&1; parity^=data;
        mouse_edge(1,data); mouse_edge(0,data);
    }
    mouse_edge(1,parity); mouse_edge(0,parity);
    mouse_edge(1,1); mouse_edge(0,1); mouse_edge(1,1);
}
int main(void) {
    unsigned char port,value;
    adapter_message_t event;
    for(port=0;port<PS2_PORTS;++port) {
        frame(port,0x5A,0,0); assert(ps2_rx_pop(port,&value) && value==0x5A);
        frame(port,0x5A,1,0); assert(!ps2_rx_pop(port,&value) && ps2_rx_error[port]==1);
        ps2_clear_rx(port); queue_overflow=0;
        frame(port,0x5A,0,1); assert(!ps2_rx_pop(port,&value) && ps2_rx_error[port]==2);
        ps2_clear_rx(port); queue_overflow=0;
        frame(port,0xA5,0,0); assert(ps2_rx_pop(port,&value) && value==0xA5);
    }
    PINA=0xC0; PINB=0x30; hardware_init();
    mouse_enabled=1; mouse.id=3; mouse.index=mouse.buttons=0;
    assert(queue_push(host_bytes[0],host_bytes[1],host_bytes[2],host_bytes[3]));
    host_update_ready(); PINB|=(1<<HOST_LATCH_BIT); irq();
    /* Host clocks and mouse RX IRQs interleave; no foreground decoding runs. */
    mixed_byte(0x28); mixed_byte(3); mixed_byte(254); mixed_byte(0);
    assert(host_bits==32 && host_active && !ps2_rx_error[PS2_PORT_MOUSE]);
    PINB&=(unsigned char)~(1<<HOST_LATCH_BIT); irq();
    ps2_process_rx();
    assert(mouse_pending[0]==3 && mouse_pending[1]==-2 && mouse_pending[2]==0 && !queue_overflow);
    mixed_byte(0x29); mixed_byte(0); mixed_byte(0); mixed_byte(0); ps2_process_rx();
    assert(queue_pop(&event) && event.type==ADAPT_MSG_MOUSE_BTN && event.value_lo==1);
    mixed_byte(8); mixed_byte(0); mixed_byte(0); mixed_byte(0); ps2_process_rx();
    assert(queue_pop(&event) && event.type==ADAPT_MSG_MOUSE_BTN && event.value_lo==0);
    assert(!mouse_pending[2]);
    mixed_byte(8); mixed_byte(0); mixed_byte(0); mixed_byte(1); ps2_process_rx();
    assert(mouse_pending[2]==1); /* Real scrolling still survives validation. */
    frame(PS2_PORT_MOUSE,8,0,0); ps2_process_rx(); assert(mouse.index==1);
    frame(PS2_PORT_MOUSE,7,1,0); frame(PS2_PORT_MOUSE,0,0,0); frame(PS2_PORT_MOUSE,0,0,0);
    ps2_process_rx();
    assert(mouse_stream_bad && mouse_retry_requested && !mouse.index && !mouse_pending_any());
    mouse_last_command=0x55; mouse_service_retry(); assert(mouse_last_command==0x55);
    assert(queue_pop(&event) && event.type==ADAPT_MSG_STATUS && event.device==ADAPT_DEV_MOUSE &&
           event.value_lo==ADAPT_STATUS_PS2_RX_ERROR && event.value_hi==1 && queue_overflow);
    frame(PS2_PORT_MOUSE,8,0,0); frame(PS2_PORT_MOUSE,3,0,0);
    frame(PS2_PORT_MOUSE,0,0,0); frame(PS2_PORT_MOUSE,0,0,0); ps2_process_rx();
    assert(!mouse_pending_any() && !mouse.index); /* Await resync; never invent a wheel event. */
    puts("PS/2 RX parity/stop validation and next-frame recovery passed"); return 0;
}
