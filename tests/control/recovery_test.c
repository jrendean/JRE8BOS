#include <assert.h>
#include <stdio.h>
#include <string.h>
#define main adapter_main
#include "../../src/firmware/Input/input_adapter_attiny861.c"
#undef main
#include "adapter_host.inc"

/* Independent receiver: the existing ABI resets held state on INPUT_LOST.
 * Text/navigation are counted separately so state replay cannot retype input. */
static unsigned char keys[64],buttons,characters[64],chars,navigation,losses,diagnostics;
static unsigned int motion,wheel;
static void drain(void) {
    adapter_message_t event; unsigned int count=0;unsigned char index,mask;
    while(read_message(&event)) {
        assert(++count<1024);
        if(event.type==ADAPT_MSG_STATUS && event.device==ADAPT_DEV_KEYBOARD && event.value_lo==ADAPT_STATUS_INPUT_LOST) {
            memset(keys,0,sizeof keys);buttons=0;++losses;
        } else if(event.type==ADAPT_MSG_KEY_DOWN || event.type==ADAPT_MSG_KEY_UP) {
            assert(event.device==0 && event.value_hi<2);
            index=(event.value_lo>>3)+(event.value_hi?32:0);mask=1<<(event.value_lo&7);
            if(event.type==ADAPT_MSG_KEY_DOWN) keys[index]|=mask;else keys[index]&=(unsigned char)~mask;
        } else if(event.type==ADAPT_MSG_KEY_CHAR) {
            assert(chars<sizeof characters);characters[chars++]=event.value_lo;
        } else if(event.type==ADAPT_MSG_KEY_NAV) ++navigation;
        else if(event.type==ADAPT_MSG_MOUSE_BTN) buttons=event.value_lo;
        else if(event.type==ADAPT_MSG_MOUSE_MOVE) ++motion;
        else if(event.type==ADAPT_MSG_MOUSE_WHEEL) ++wheel;
        else if(event.type==ADAPT_MSG_STATUS && event.device==ADAPT_DEV_MOUSE && event.value_lo==0xD0) ++diagnostics;
    }
}
static unsigned char held(unsigned char scan,unsigned char extended) {
    return keys[(scan>>3)+(extended?32:0)]&(1<<(scan&7));
}
static void key(unsigned char scan,unsigned char extended,unsigned char down) {
    if(extended) ps2_process_keyboard_byte(0xE0);
    if(!down) ps2_process_keyboard_byte(0xF0);
    ps2_process_keyboard_byte(scan);
}
static void packet(unsigned char status,unsigned char x,unsigned char y,unsigned char z) {
    ps2_process_mouse_byte(status);ps2_process_mouse_byte(x);ps2_process_mouse_byte(y);
    if(mouse.id) ps2_process_mouse_byte(z);
}
static void fill(void) {
    unsigned char i;
    for(i=0;i<QUEUE_SIZE-1;++i) assert(queue_push(ADAPT_MSG_STATUS,0,0x55,0));
}
static void lose(void) {
    fill();assert(!queue_push(ADAPT_MSG_STATUS,0,0x55,0));drain();
}
static void test_mouse(void) {
    packet(9,0,0,0);drain();assert(buttons==1);
    lose();assert(losses==1 && buttons==1); /* Unchanged held button replay. */
    packet(8,0,0,0);drain();assert(!buttons);
    fill();packet(9,0,0,0);packet(8,0,0,0);drain();
    assert(losses==2 && !buttons && !motion && !wheel); /* Dropped press then release. */
    mouse.id=4;packet(8,0,0,0x30);drain();assert(buttons==0x18);
    lose();assert(buttons==0x18);
    packet(8,0,0,0);drain();assert(!buttons && !motion && !wheel);
}
static void test_keyboard(void) {
    key(0x1D,0,1);key(0x75,1,1);drain();assert(held(0x1D,0) && held(0x75,1));
    assert(chars==1 && navigation==1);
    lose();assert(losses==1 && held(0x1D,0) && held(0x75,1));
    assert(chars==1 && navigation==1); /* Raw states only, never typed text/nav. */
    key(0x1D,0,0);key(0x75,1,0);drain();
    fill();key(0x1C,0,1);key(0x1C,0,0);key(0x32,0,1);drain();
    assert(!held(0x1C,0) && held(0x32,0) && chars==1);
    key(0x32,0,0);drain();assert(!held(0x32,0));
    key(0x07,0,1);drain();assert(diagnostics==1);
    lose();assert(held(0x07,0) && diagnostics==1); /* F12 replay is not a command. */
    key(0x07,0,0);drain();
}
static void test_modifiers(void) {
    key(0x12,0,1);key(0x59,0,1);key(0x1C,0,1);key(0x1C,0,0);drain();
    key(0x12,0,0);key(0x32,0,1);key(0x32,0,0);drain();
    assert(chars==2 && characters[0]=='A' && characters[1]=='B');
    key(0x59,0,0);key(0x14,0,1);key(0x14,1,1);key(0x14,0,0);
    key(0x21,0,1);key(0x21,0,0);drain();assert(characters[2]==3);
    key(0x14,1,0);
    key(0x14,0,1);key(0x14,1,1);key(0x14,1,0);
    key(0x21,0,1);key(0x21,0,0);drain();assert(characters[3]==3);
    key(0x14,0,0);
    key(0x58,0,1);key(0x58,0,1);key(0x58,0,0); /* Caps typematic must not retoggle. */
    key(0x12,0,1);key(0x59,0,1);key(0x12,0,0);key(0x1C,0,1);key(0x1C,0,0);drain();
    assert(characters[4]=='a'); /* Shift XOR Caps, with right Shift still held. */
    key(0x59,0,0);key(0x58,0,1);key(0x58,0,0);
}
static void test_protocol(void) {
    static const unsigned char pause[]={0xE1,0x14,0x77,0xE1,0xF0,0x14,0xF0,0x77};
    unsigned char i;
    key(0x83,0,1);drain();assert(held(0x83,0) && !held(3,0));
    key(0x83,0,0);drain();assert(!held(0x83,0));
    key(0x12,1,1);key(0x7C,1,1);drain();assert(!held(0x12,1) && held(0x7C,1));
    key(0x7C,1,0);key(0x12,1,0);drain();
    for(i=0;i<sizeof pause;++i) ps2_process_keyboard_byte(pause[i]);
    drain();assert(!held(0x77,0) && !ps2_ctrl_down && !chars);
    ps2_process_keyboard_byte(0xE1);ps2_process_keyboard_byte(0x1C);drain();
    assert(chars==1 && characters[0]=='a'); /* Malformed/truncated sequence recovers. */
    ps2_process_keyboard_byte(0xFF);drain();assert(!held(0x1C,0) && !held(0x7F,0));
    ps2_process_keyboard_byte(0);drain();assert(!held(0,0) && chars==1);
}
static void start_host(void) {host_update_ready();host_pins(0x30|(1<<HOST_LATCH_BIT));}
static void test_host(void) {
    unsigned int i;unsigned char prior;
    key(0x1C,0,1);drain();assert(held(0x1C,0));
    key(0x1C,0,0);start_host();
    host_pins(PINB|(1<<HOST_CLOCK_BIT));host_pins(PINB&(unsigned char)~(1<<HOST_CLOCK_BIT));
    host_pins(0x30);drain();assert(losses==1 && !held(0x1C,0));
    key(0x32,0,1);drain();key(0x32,0,0);start_host();
    for(i=0;i<HOST_TRANSACTION_TIMEOUT;++i) host_service_timeout();
    host_pins(0x30);drain();assert(losses==2 && !held(0x32,0));
    prior=losses;assert(queue_push(ADAPT_MSG_STATUS,0,0x55,0));start_host();
    for(i=0;i<32;++i){host_pins(PINB|(1<<HOST_CLOCK_BIT));host_pins(PINB&(unsigned char)~(1<<HOST_CLOCK_BIT));}
    for(i=0;i<HOST_TRANSACTION_TIMEOUT;++i) host_service_timeout();
    host_pins(0x30);drain();assert(losses==prior); /* Complete frame is not lost. */
    start_host();host_pins(0x30);drain();assert(losses==prior); /* Empty read too. */
}
static void test_reset(void) {
    key(0x1D,0,1);key(0x12,0,1);key(0x14,0,1);drain();
    ps2_rx_error[PS2_PORT_KEYBOARD]=1;ps2_process_rx();drain();
    assert(!held(0x1D,0) && !ps2_shift_down && !ps2_ctrl_down);
    key(0x1D,0,1);drain();ps2_process_keyboard_byte(0xAA);drain();
    assert(!held(0x1D,0));
    packet(9,0,0,0);drain();assert(buttons==1);
    assert(mouse_emit(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,10,0));
    ps2_process_mouse_byte(0xAA);drain();
    assert(!buttons && mouse_stream_bad && mouse_retry_requested && !mouse_pending_any());
}
int main(int argc,char** argv) {
    assert(argc==2);
    PINA=0xFC;PINB=0x30;hardware_init();mouse_enabled=1;mouse.id=ATTINY_MOUSE_WHEEL?3:0;
    if(!strcmp(argv[1],"mouse")) test_mouse();
    else if(!strcmp(argv[1],"keyboard")) test_keyboard();
    else if(!strcmp(argv[1],"modifiers")) test_modifiers();
    else if(!strcmp(argv[1],"protocol")) test_protocol();
    else if(!strcmp(argv[1],"host")) test_host();
    else if(!strcmp(argv[1],"reset")) test_reset();
    else assert(0);
    puts("PASS: production held-state, modifiers, scan parsing, host abort and device-reset recovery");return 0;
}
