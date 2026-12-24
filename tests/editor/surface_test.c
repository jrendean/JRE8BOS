/* Real renderer with independent terminal/cache observers. Portable fixtures
 * allocate the flat work area: their linked code may occupy physical $4000. */
#define APP_EDITOR_MODELESS
#include "app_editor.h"
#include "app_overlay.h"
#include <stdio.h>
#include <string.h>
static unsigned char test_flat[512];
#undef APP_OVERLAY_SCRATCH
#define APP_OVERLAY_SCRATCH test_flat
#include "../../src/apps/common/app_editor_screen.c"

volatile unsigned int surface_test_failure;
volatile unsigned char surface_test_finished;
#define CHECK(c) do {if(!(c)){surface_test_failure=__LINE__;return;}}while(0)
static app_editor_state state;
static unsigned char shadow[2000],pixels[2000],colors[2000];
static unsigned int writes,stores;
static unsigned char tx,ty,ink,fail_read;
static unsigned char transfer(void* ignored,unsigned int at,unsigned char* data,unsigned int n,unsigned char write) {
    (void)ignored;at-=APP_EDITOR_WORK_BYTES;
    if(at+n>sizeof shadow) {surface_test_failure=__LINE__;return 0;}
    if(write) {memcpy(shadow+at,data,n);++stores;}
    else {if(fail_read)return 0;memcpy(data,shadow+at,n);}
    return 1;
}
void app_terminal_goto(unsigned char x,unsigned char y) {tx=x;ty=y;}
void app_terminal_putc(char c) {
    if(tx>=80 || ty>=25){surface_test_failure=__LINE__;return;}
    pixels[(unsigned int)ty*80+tx]=(unsigned char)c;
    colors[(unsigned int)ty*80+tx]=ink;++tx;++writes;
}
void app_terminal_style(unsigned char value) {ink=value;}
void app_terminal_begin(void) {surface_test_failure=__LINE__;}
void app_terminal_end(void) {surface_test_failure=__LINE__;}
void app_terminal_cursor(unsigned char x,unsigned char y,unsigned char visible) {(void)x;(void)y;(void)visible;surface_test_failure=__LINE__;}
unsigned int app_editor_line_start(app_editor_state* s,unsigned int n) {(void)s;(void)n;surface_test_failure=__LINE__;return 0;}
unsigned int app_editor_line_end(app_editor_state* s,unsigned int n) {(void)s;(void)n;surface_test_failure=__LINE__;return 0;}
unsigned int app_text_length(const app_text_buffer* b) {(void)b;surface_test_failure=__LINE__;return 0;}
int app_text_get(app_text_buffer* b,unsigned int n) {(void)b;(void)n;surface_test_failure=__LINE__;return -1;}
int app_editor_input(void) {surface_test_failure=__LINE__;return -1;}
void app_editor_vertical(app_editor_state* s,unsigned char down) {(void)s;(void)down;surface_test_failure=__LINE__;}
static void tests(void) {
    char base[81];unsigned char saved[80];unsigned int i,previous_stores;
    memset(&state,0,sizeof state);state.work=transfer;app_editor_display=&state;
    strcpy(state.message,"feedback");memset(base,'A',80);base[80]=0;
    app_editor_screen_row(3,base);CHECK(writes==80 && !strcmp(state.message,"feedback"));
    state.command_mode='e';writes=0;
    app_editor_screen_panel(3,9,62,"hello",0,0);CHECK(writes==62);
    for(i=0;i<80;++i) {
        if(i<9 || i>70) CHECK(pixels[240+i]=='A' && shadow[240+i]=='A' && colors[240+i]==0x61);
        else CHECK(colors[240+i]==0xC0);
    }
    writes=0;previous_stores=stores;
    app_editor_screen_panel(3,9,62,"hello",0,0);CHECK(!writes && stores==previous_stores);
    writes=0;app_editor_screen_panel(3,12,31,"selected",1,0);CHECK(writes==31);
    for(i=12;i<=42;++i) CHECK(colors[240+i]==0x61);
    writes=0;app_editor_screen_panel(3,12,31,"selected",1,0);CHECK(!writes);
    writes=0;app_editor_screen_panel(3,12,31,"selected",0,0);CHECK(writes==31);
    for(i=12;i<=42;++i) CHECK(colors[240+i]==0xC0);
    memcpy(saved,shadow+240,80);previous_stores=stores;fail_read=1;
    app_editor_screen_panel(3,9,62,"read failed",0,0);
    CHECK(stores==previous_stores && !memcmp(saved,shadow+240,80));
    CHECK(!strcmp(state.message,"feedback"));
    fail_read=0;writes=0;app_editor_screen_row(3,base);CHECK(writes==80);
    for(i=0;i<80;++i) CHECK(shadow[240+i]=='A');
    writes=0;app_editor_screen_panel(25,9,62,"bad row",0,0);
    app_editor_screen_panel(3,79,2,"bad span",0,0);CHECK(!writes);
#ifndef SURFACE_Z80_TEST
    puts("PASS: panel clipping, unchanged spans, selection colors, feedback and failed-read recovery");
#endif
}
void surface_test_stop(void) {for(;;){}}
#ifdef SURFACE_Z80_TEST
void system_main(void) {tests();surface_test_finished=1;surface_test_stop();}
#else
int main(void) {tests();return surface_test_failure?1:0;}
#endif
