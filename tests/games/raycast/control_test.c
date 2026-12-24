/* Real sampler/consumer and input decoder; only hardware event/clock IO is
 * substituted. Check observable command order and edge ownership. */
#include "../../../src/apps/games/raycast/control.h"
#include "app_control.h"
#include "app_platform_vera.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static os_input_event_t event;
static unsigned char pending;
static unsigned char poll_event(os_input_event_t* e) {
    if(!pending) return 0;
    *e=event;pending=0;return 1;
}
#undef app_input_poll
#define app_input_poll poll_event
#include "../../../src/apps/games/raycast/control.c"
unsigned char app_control_event_is_abort(const os_input_event_t* e) {(void)e;return 0;}
unsigned char app_platform_vera_read_reg(unsigned char r) {(void)r;return 1;}
void app_platform_vera_write_reg(unsigned char r,unsigned char v) {(void)r;(void)v;}
void rc_audio_tick(void) {}
#ifdef CONTROL_Z80_TEST
volatile unsigned int control_test_failure;
volatile unsigned char control_test_finished;
void control_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){control_test_failure=__LINE__;control_test_stop();}}while(0)
#endif
static void tick(void) {unsigned char i;for(i=0;i<6;++i) rc_clock();}
static void tap(unsigned char c) {
    memset(&event,0,sizeof event);event.type=INPUT_ADAPTER_MSG_KEY_CHAR;
    event.value_lo=c;pending=1;rc_poll();assert(!pending);
}
static void run(void) {
    rc_command c;
    unsigned char i;
    rc_controls_init();tap('m');tap('r');tap('t');tap('[');tap(']');tap('v');tap('h');tap('k');
    assert(rc_extra==255);
    rc_controls_init();rc_timing_active=1;
    assert(!rc_extra);
    rc_input.snes[0]=APP_SNES_UP;tick();
    rc_input.snes[0]=APP_SNES_DOWN;tick();
    /* A tap during rendering belongs to the next unconsumed model step,
     * without waiting for another six video ticks or adding a model step. */
    tap(' ');tap('e');
    assert(rc_command_next(&c) && c.forward==1 && c.fire && c.use);
    assert(rc_command_next(&c) && c.forward==-1 && !c.fire && !c.use);
    assert(!rc_command_next(&c) && rc_video_frames==12 && !rc_dropped_steps);
    /* With no queued step, retain the tap until the regular sample. */
    tap(' ');assert(!rc_command_next(&c));tick();
    assert(rc_command_next(&c) && c.fire && !c.use);
    tick();assert(rc_command_next(&c) && !c.fire);
    /* Held fire still repeats at the unchanged simulation rate. */
    rc_input.snes[0]=APP_SNES_A;
    for(i=0;i<3;++i) {tick();assert(rc_command_next(&c) && c.fire);}
    rc_input.snes[0]=0;tick();assert(rc_command_next(&c) && !c.fire);
    rc_input.pressed[0]=APP_SNES_X;tick();assert(rc_command_next(&c) && c.use && !c.fire);
    tick();assert(rc_command_next(&c) && !c.use);
    tap('e');rc_timing_reset();tick();
    assert(rc_command_next(&c) && !c.use && !c.fire);
    for(i=0;i<9;++i) tick();
    assert(rc_dropped_steps==1);
    for(i=0;i<8;++i) assert(rc_command_next(&c));
    assert(!rc_command_next(&c));
    rc_controls_init();
    memset(&event,0,sizeof event);event.device=INPUT_ADAPTER_DEV_MOUSE;
    event.type=INPUT_ADAPTER_MSG_MOUSE_MOVE;event.value_lo=3;event.value_hi=254;
    pending=1;rc_poll();assert(rc_input.mouse_x==3 && rc_input.mouse_y==-2 && !rc_menu_actions);
    event.type=INPUT_ADAPTER_MSG_MOUSE_WHEEL;event.value_lo=1;event.value_hi=0;
    pending=1;rc_poll();assert(rc_input.wheel==1 && !rc_menu_actions);
    event.type=INPUT_ADAPTER_MSG_MOUSE_BTN;event.value_lo=1;
    pending=1;rc_poll();assert(rc_menu_actions&APP_ACTION_CONFIRM);
}
#ifdef CONTROL_Z80_TEST
void system_main(void) {run();control_test_finished=1;control_test_stop();}
#else
int main(void) {run();puts("PASS: command FIFO, late taps, held fire, reset and bounded overload");return 0;}
#endif
