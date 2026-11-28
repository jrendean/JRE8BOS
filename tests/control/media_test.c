#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_media.h"
#ifdef MEDIA_Z80_TEST
volatile unsigned int media_test_failure;
volatile unsigned char media_test_finished;
void media_test_stop(void) { media_test_finished = 1; for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { media_test_failure = __LINE__; media_test_finished = 1; media_test_stop(); } } while (0)
#endif
static app_input_state_t input;
static app_graphics_session_t session;
static unsigned char registers[32], viewport[4], palette[512], psg[64], sprite;
static unsigned char clear_calls, serial_count, serial_ready;
static unsigned int polls, ready_after, checks, abort_after, data_writes;
static unsigned long address;
static void event(unsigned char type, unsigned char device, unsigned char lo, unsigned char hi) {
    os_input_event_t e;
    e.type=type; e.device=device; e.value_lo=lo; e.value_hi=hi;
    app_input_apply(&input,&e);
}
void app_platform_vera_write_reg(unsigned char r, unsigned char v) {
    if (r == 7) { assert(v == 1); registers[7] &= 0xFE; return; }
    if (r >= 9 && r <= 12 && registers[5] == 2) { viewport[r-9]=v; return; }
    registers[r]=v;
    if (r==0) address=(address & 0x1FF00UL)|v;
    if (r==1) address=(address & 0x100FFUL)|((unsigned long)v<<8);
    if (r==2) address=(address & 0xFFFFUL)|((unsigned long)(v&1)<<16);
    if (r==3) {
        ++data_writes;
        if (address >= 0x1FA00UL && address < 0x1FC00UL) palette[(unsigned int)(address-0x1FA00UL)]=v;
        if (address >= 0x1F9C0UL && address < 0x1FA00UL) psg[(unsigned char)(address-0x1F9C0UL)]=v;
        if (address==0x1FC06UL) sprite=v;
        if (registers[2]&0x10) ++address;
    }
}
unsigned char app_platform_vera_read_reg(unsigned char r) {
    if (r==7) { if (++polls == ready_after) registers[7]|=1; return registers[7]; }
    if (r>=9 && r<=12 && registers[5]==2) return viewport[r-9];
    if (r!=3) return registers[r];
    assert(address>=0x1FA00UL && address<0x1FC00UL);
    return palette[(unsigned int)(address-0x1FA00UL)]; /* stalled read increment */
}
unsigned char app_platform_serial_ready(void) { ++checks; return serial_ready; }
void app_platform_serial_putc(unsigned char c) { assert(c=='x'); ++serial_count; }
static unsigned char checkpoint(void) { return ++checks==abort_after; }
static void clear(void) {
    assert(registers[9]==0x11 && registers[10]==0x80 && registers[11]==0x40);
    assert(palette[30]==0xBB && palette[31]==0x0B && sprite==0);
    ++clear_calls;
}
static void input_checks(void) {
    app_input_reset(&input);
    event(INPUT_ADAPTER_MSG_KEY_DOWN,0,0x6B,1);
    assert(app_input_key_down(&input,0x6B,1) && !app_input_key_down(&input,0x6B,0));
    assert(app_input_actions(&input,0)&APP_ACTION_LEFT);
    app_input_begin_frame(&input); assert(app_input_actions(&input,0)&APP_ACTION_LEFT);
    event(INPUT_ADAPTER_MSG_KEY_UP,0,0x6B,1); assert(!app_input_actions(&input,0));
    event(INPUT_ADAPTER_MSG_KEY_DOWN,0,0x74,1);
    event(INPUT_ADAPTER_MSG_KEY_UP,0,0x74,1);
    assert(!app_input_key_down(&input,0x74,1));
    assert(app_input_actions(&input,0)&APP_ACTION_RIGHT);
    app_input_begin_frame(&input); assert(!app_input_actions(&input,0));
    event(INPUT_ADAPTER_MSG_KEY_DOWN,0,0x1D,0);
    event(INPUT_ADAPTER_MSG_KEY_CHAR,0,'w',0);
    event(INPUT_ADAPTER_MSG_KEY_UP,0,0x1D,0);
    event(INPUT_ADAPTER_MSG_KEY_CHAR,0,'x',0);
    assert(app_input_actions(&input,0)==APP_ACTION_UP);
    app_input_begin_frame(&input); assert(!app_input_actions(&input,0));
    event(INPUT_ADAPTER_MSG_KEY_NAV,0,INPUT_ADAPTER_KEY_LEFT,0);
    event(INPUT_ADAPTER_MSG_KEY_NAV,0,0xFF,0);
    assert(app_input_actions(&input,0)==APP_ACTION_LEFT);
    app_input_begin_frame(&input); assert(!app_input_actions(&input,0));
    event(INPUT_ADAPTER_MSG_KEY_CHAR,0,'q',0); event(INPUT_ADAPTER_MSG_KEY_CHAR,0,'x',0);
    assert(app_input_actions(&input,0)&APP_ACTION_QUIT);
    event(INPUT_ADAPTER_MSG_SNES_STATE,4,0x10,1);
    assert(input.snes[3]==0x110 && input.pressed[3]==0x110 && input.known_ports==8);
    assert(app_input_actions(&input,4)&APP_ACTION_CONFIRM);
    app_input_begin_frame(&input); assert(input.pressed[3]==0 && input.snes[3]==0x110);
    event(INPUT_ADAPTER_MSG_SNES_STATE,4,0,0); assert(input.released[3]==0x110);
    event(INPUT_ADAPTER_MSG_MOUSE_MOVE,5,0x80,0x7F);
    assert(input.mouse_x==-128 && input.mouse_y==127);
    input.mouse_x=32760; input.mouse_y=-32760;
    event(INPUT_ADAPTER_MSG_MOUSE_MOVE,5,127,0x80);
    assert(input.mouse_x==32767 && input.mouse_y==-32767);
    event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,5,0xFF,0); assert(input.wheel==-1);
    event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,5,4,1); assert(input.wheel==-1);
    event(INPUT_ADAPTER_MSG_MOUSE_BTN,5,3,0); event(INPUT_ADAPTER_MSG_MOUSE_BTN,5,1,0);
    assert(input.buttons==1 && input.buttons_pressed==3 && input.buttons_released==2);
    event(INPUT_ADAPTER_MSG_STATUS,5,INPUT_ADAPTER_STATUS_INPUT_LOST,0);
    assert(input.buttons==1 && input.known_ports==8 && !input.input_lost);
    event(INPUT_ADAPTER_MSG_STATUS,0,INPUT_ADAPTER_STATUS_INPUT_LOST,0);
    assert(!input.buttons && !input.known_ports && !input.snes[3] && input.input_lost);
    app_input_begin_frame(&input); assert(!input.input_lost);
    app_input_apply(&input,0);
    assert(!app_input_snes_state(0,1,&input.snes[0]));
    assert(app_input_move_axis(152,20,304)==172);
    assert(app_input_move_axis(172,-128,304)==44);
    assert(app_input_move_axis(279,127,304)==304);
    assert(app_input_move_axis(112,-128,224)==0);
    assert(app_input_move_axis(0,(-32767-1),304)==0);
    assert(app_input_move_axis(65535u,(-32767-1),65535u)==32767);
    assert(app_input_move_axis(40000u,32767,65535u)==65535u);
    assert(app_input_move_axis(65535u,0,304)==304);
    assert(app_input_move_axis(0,1,0)==0);
}
static void frame_checks(void) {
    registers[6]=0xA5; registers[7]=0x0F;
    ready_after=3; polls=0;
    assert(app_frame_wait(5,0)==APP_FRAME_OK && polls==3);
    assert(registers[6]==0xA5 && (registers[7]&0x0E)==0x0E);
    ready_after=100; polls=0;
    assert(app_frame_wait(7,0)==APP_FRAME_TIMEOUT && polls==7);
    polls=checks=0; abort_after=2;
    assert(app_frame_wait(7,checkpoint)==APP_FRAME_ABORTED && polls==1);
    polls=0; assert(app_frame_wait(0,0)==APP_FRAME_TIMEOUT && polls==0);
}
static void graphics_checks(void) {
    unsigned int i, before;
    assert(app_graphics_asset_range(0x10000UL,38400u));
    assert(!app_graphics_asset_range(0x0EFFFUL,2));
    assert(!app_graphics_asset_range(0x1C01FUL,2));
    assert(!app_graphics_asset_range(0x1F9BFUL,2));
    assert(!app_graphics_asset_range(0x3FFFUL,2));
    assert(!app_graphics_asset_range(0x1FFFFUL,2));
    assert(!app_graphics_asset_range(0x10000UL,0));
    for(i=0;i<512;++i) palette[i]=(unsigned char)i;
    for(i=0;i<4;++i) viewport[i]=(unsigned char)(30+i);
    registers[9]=0x11; registers[10]=0x80; registers[11]=0x40;
    os->vera_clear=clear;
    assert(app_graphics_capture(&session,1));
    assert(!app_graphics_capture(&session,0));
    memset(palette,0,512); memset(viewport,0,4); memset(psg,255,64); sprite=12;
    app_graphics_restore(&session);
    assert(clear_calls==1 && !session.captured);
    for(i=0;i<4;++i) assert(viewport[i]==30+i);
    for(i=32;i<512;++i) assert(palette[i]==(unsigned char)i);
    for(i=0;i<64;++i) assert(psg[i]==0);
    before=data_writes; app_graphics_restore(&session); assert(before==data_writes);
    assert(!app_vera_psg_set(16,1181,32,63,0xC0));
    assert(!app_vera_psg_set(0,1181,64,63,0xC0));
    assert(!app_vera_psg_set(0,1181,32,63,1));
    assert(data_writes==before);
    assert(app_vera_psg_set(15,1181,32,63,0xC0));
    assert(psg[60]==0x9D && psg[61]==4 && psg[62]==0xE0 && psg[63]==63);
}
#ifdef MEDIA_Z80_TEST
void system_main(void) {
#else
int main(void) {
#endif
    assert(app_capabilities_default()->declared & APP_CAP_VERA);
    assert(app_capabilities_default()->led_count==2);
    assert(app_capabilities_default()->vera_major==0);
    input_checks(); frame_checks(); graphics_checks();
    checks=0; assert(!app_serial_debug_write("x",3) && checks==3 && !serial_count);
    serial_ready=1; checks=0;
    assert(app_serial_debug_write("xx",2) && checks==2 && serial_count==2);
    assert(!app_serial_debug_write(0,5));
#ifdef MEDIA_Z80_TEST
    media_test_finished = 1;
    media_test_stop();
#else
    puts("shared media input/timing/graphics/audio/serial tests passed"); return 0;
#endif
}
