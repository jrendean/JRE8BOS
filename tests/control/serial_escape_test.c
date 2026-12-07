/* Independent UART arrival/raster model: exercise the shared decoder with
 * both target compilers, without a terminal, adapter firmware or an IRQ timer. */
#include "sys_input.h"

volatile unsigned int escape_test_failure;
volatile unsigned char escape_test_finished;
#define CHECK(c) do { if(!(c)) { escape_test_failure=__LINE__; return; } } while(0)
static unsigned char data[16],head,tail,stopped;
static unsigned long arrival[16],now;
static unsigned int raster_reads;
static unsigned int scanline;
static unsigned char fraction;
static input_adapter_message_t adapter;
static unsigned char ready;

void platform_input_adapter_init(void) {}
unsigned char platform_input_adapter_ready(void) { return ready; }
void platform_input_adapter_read_message(input_adapter_message_t* event) {
    *event=adapter;ready=0;
}
unsigned char platform_console_has_input(void) {
    return tail<head && now>=arrival[tail];
}
char platform_console_getc(void) { return (char)data[tail++]; }
unsigned char platform_vera_read_reg(unsigned char reg) {
    unsigned int line;
    if(reg!=8) escape_test_failure=__LINE__; /* No ISR/CTRL/data access. */
    ++raster_reads;
    if(!stopped) {
        now+=8;fraction+=8;
        if(fraction>=32) {
            fraction-=32;
            if(++scanline==525) scanline=0;
        }
    }
    line=scanline;
    if(line>511) line=511;
    return (unsigned char)line;
}
static void reset(unsigned long time) {
    head=tail=stopped=ready=0;now=time;raster_reads=0;
    scanline=(unsigned int)(time/32);fraction=(unsigned char)(time%32);
    sys_input_init();
}
static void add(unsigned char c,unsigned int delay) {
    data[head]=c;arrival[head++]=now+delay;
}
static void tests(void) {
    sys_input_event_t key;
    input_adapter_message_t raw;
    unsigned char i;
    unsigned long start;
    reset(0);
    CHECK(!sys_input_get_event_nonblocking(&key));
    add('x',0);CHECK(sys_input_get_event_nonblocking(&key));
    CHECK(key.type==SYS_INPUT_EVENT_CHAR && key.character=='x' && !raster_reads);
    add('\r',0);add(127,0);
    CHECK(sys_input_get_event_nonblocking(&key) && key.type==SYS_INPUT_EVENT_ENTER);
    CHECK(sys_input_get_event_nonblocking(&key) && key.type==SYS_INPUT_EVENT_BACKSPACE);

    /* Ordinary phase, low-byte wrap and the clamped vertical blank interval. */
    for(i=0;i<3;++i) {
        reset(i==0?0UL:(i==1?8000UL:16000UL));start=now;add(27,0);
        CHECK(sys_input_get_event_nonblocking(&key));
        CHECK(key.type==SYS_INPUT_EVENT_CHAR && key.character==27);
        CHECK(now-start>=8000 && now-start<9000);
        CHECK(!sys_input_get_event_nonblocking(&key));
        add('x',0);CHECK(sys_input_get_event_nonblocking(&key) && key.character=='x');
    }
    for(i=0;i<4;++i) {
        reset(0);add(27,0);add('[',1000);add((unsigned char)('A'+i),2000);
        CHECK(sys_input_get_event_nonblocking(&key));
        CHECK(key.type==(i==0?SYS_INPUT_EVENT_UP:i==1?SYS_INPUT_EVENT_DOWN:
                         i==2?SYS_INPUT_EVENT_RIGHT:SYS_INPUT_EVENT_LEFT));
        CHECK(now>=2000 && now<3000);
        CHECK(!sys_input_get_event_nonblocking(&key));
    }
    reset(0);add(27,0);add('[',0);add('D',0);
    CHECK(sys_input_poll_event(&raw) && raw.type==INPUT_ADAPTER_MSG_KEY_NAV &&
          raw.value_lo==INPUT_ADAPTER_KEY_LEFT);
    reset(0);add(27,0);add('[',1000);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    add('D',0);CHECK(sys_input_get_event_nonblocking(&key) && key.character=='D');
    reset(0);add(27,0);add('[',10000);add('A',10000);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    now=10000;
    CHECK(sys_input_get_event_nonblocking(&key) && key.character=='[');
    CHECK(sys_input_get_event_nonblocking(&key) && key.character=='A');

    /* Fallback retains following bytes, including Ctrl-C and another Escape. */
    reset(0);add(27,0);add('[',0);add(3,0);
    CHECK(sys_input_poll_event(&raw) && raw.value_lo==27);
    CHECK(sys_input_poll_event(&raw) && raw.value_lo==3);
    reset(0);add(27,0);add('x',0);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character=='x');
    reset(0);add(27,0);add(27,0);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    CHECK(!sys_input_get_event_nonblocking(&key));

    reset(0);stopped=1;add(27,0);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    CHECK(raster_reads<1100 && !now); /* Broken raster cannot hang input. */
    reset(0);add(27,0);add('x',0);
    CHECK(sys_input_get_event_nonblocking(&key) && key.character==27);
    sys_input_init();CHECK(!sys_input_get_event_nonblocking(&key));

    reset(0);add(27,0);
    adapter.type=INPUT_ADAPTER_MSG_KEY_CHAR;adapter.device=0;
    adapter.value_lo='k';adapter.value_hi=0;ready=1;
    CHECK(sys_input_poll_event(&raw) && raw.value_lo=='k' && !raster_reads);
    CHECK(sys_input_poll_event(&raw) && raw.value_lo==27);
    CHECK(!sys_input_poll_event(&raw));
}
void escape_test_stop(void) { for(;;) {} }
#ifdef ESCAPE_Z80_TEST
void system_main(void) {
    tests();escape_test_finished=1;escape_test_stop();for(;;) {}
}
#else
int main(void) { tests();return escape_test_failure?1:0; }
#endif
