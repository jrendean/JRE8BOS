#include "app_common.h"
#include "../../src/apps/utils/app_mod_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static app_mod_song song;
static unsigned char cache[APP_PCM_CACHE];
static char cells[12][40];
static unsigned char x,y,clears;
static unsigned int writes,moves;
#ifdef MOD_UI_Z80_TEST
volatile unsigned int mod_ui_test_failure;
volatile unsigned char mod_ui_test_finished;
void mod_ui_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_ui_test_failure=__LINE__;mod_ui_test_stop();}} while(0)
#endif
static void clear(void) {memset(cells,' ',sizeof cells);x=y=0;++clears;}
static void position(unsigned char column,unsigned char row) {assert(column<40 && row<12);x=column;y=row;++moves;}
static void put(char c) {
    if(c=='\n') {x=0;++y;return;}
    assert(x<40 && y<12);cells[y][x++]=c;++writes;
}
static void refresh(void) {
    unsigned char i;unsigned int before;
    for(i=0;i<20;++i) {
        app_mod_ui_request();before=writes;app_mod_ui_step(&song);assert(writes-before<=4);
        before=writes;app_mod_ui_step(&song);assert(writes==before); /* One field per grant. */
    }
}
static void run(void) {
    unsigned int before;
    os->vera_clear=clear;os->vera_goto=position;os->vera_putc=put;
    app_mod_ui_end();assert(!moves);
    song.order=127;song.row=63;song.channel[0].selected=31;song.channel[0].effect=14;
    song.voice[0].active=1;song.voice[0].volume=64;song.voice[0].phase=1234;
    song.voice[0].cache=cache;cache[1234>>8]=127;
    app_mod_ui_begin();refresh();
    assert(clears==1 && !memcmp(cells[2]+6,"127",3) && !memcmp(cells[2]+14,"63",2));
    assert(!memcmp(cells[4]+7,"31",2) && !memcmp(cells[4]+12,"64",2));
    assert(!memcmp(cells[4]+16,"####",4) && cells[4][22]=='E');
    before=writes;refresh();assert(writes==before); /* No redraw of unchanged fields. */
    app_mod_ui_controls(1,0);refresh();
    assert(!memcmp(cells[8],"PAUS VOL 00",11) && clears==1);
    before=writes;refresh();assert(writes==before);
    app_mod_ui_controls(0,15);refresh();assert(!memcmp(cells[8],"PLAY VOL 15",11));
    song.order=song.row=0;song.voice[0].volume=0;refresh();
    assert(!memcmp(cells[2]+6,"000",3) && !memcmp(cells[2]+14,"00",2));
    assert(!memcmp(cells[4]+12,"00",2) && !memcmp(cells[4]+16,"    ",4) && clears==1);
    app_mod_ui_end();assert(y==11);before=moves;app_mod_ui_end();assert(moves==before);
    app_mod_ui_begin();refresh();assert(clears==2 && !memcmp(cells[4]+7,"31",2));
}
#ifdef MOD_UI_Z80_TEST
void system_main(void){run();mod_ui_test_finished=1;mod_ui_test_stop();}
#else
int main(void){run();puts("PASS: bounded dirty text fields, levels, position and relaunch");return 0;}
#endif
