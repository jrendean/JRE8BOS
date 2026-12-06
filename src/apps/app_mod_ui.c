#include "app_common.h"
#include "app_mod_ui.h"
#include <string.h>
static unsigned char last[20],field,active,pending,paused,volume;
/* Single-producer scratch avoids expensive cc65 stack-based field access. */
static unsigned char c,kind,n,x,y,i;
static int sample;
static const app_pcm_voice* v;
static const app_mod_song* song;
static const char* caption;
static void put(char value) {app_vera_putc(value);}
static void position(unsigned char column,unsigned char row) {app_vera_goto(column,row);}
static void text(const char* p) {caption=p;while(*caption) put(*caption++);}
static void number(void) {
    c='0';while(n>=10) {n-=10;++c;}
    put(c);put('0'+n);
}
void app_mod_ui_begin(void) {
    app_vera_clear();
    text("\n\nORDER 000 ROW 00\nCH PAN INST VOL LEVEL FX\n1  L\n2  R\n3  R\n4  L\nPLAY VOL 12\nSPACE/P pause R restart +/- vol\nQ/Ctrl-C stop");
    paused=0;volume=12;
    memset(last,255,sizeof last);field=0;active=pending=1;position(0,0);
}
void app_mod_ui_request(void) {pending=1;if(field==20) field=0;}
void app_mod_ui_controls(unsigned char p,unsigned char v) {paused=p;volume=v;}
void app_mod_ui_step(const app_mod_song* s) {
    song=s;
    if(!pending || field>=20) return;
    pending=0;
    i=field++;y=2;
    if(i>=18) {
        n=volume;x=9;y=8;kind=0;
        if(i==18) {n=paused;x=0;kind=4;}
    }
    else if(i<2) {n=i?song->row:song->order;x=i?14:6;kind=0;}
    else {
        c=(i-2)>>2;kind=(i-2)&3;v=&song->voice[c];y=c+4;
        if(kind==0) {n=song->channel[c].selected;x=7;}
        else if(kind==1) {n=v->volume;x=12;}
        else if(kind==2) {
            n=0;
            if(v->active && v->cache) {
                sample=(signed char)v->cache[v->phase>>8];if(sample<0) sample=-sample;
                n=(unsigned char)(((unsigned int)sample*v->volume+2047)>>11);
            }
            x=16;
        } else {n=song->channel[c].effect;x=22;}
    }
    if(n==last[i]) return;
    last[i]=n;position(x,y);
    if(kind==4) text(n?"PAUS":"PLAY");
    else if(kind==2) {for(c=0;c<4;++c) put(c<n?'#':' ');}
    else if(kind==3) put("0123456789ABCDEF"[n]);
    else {
        if(!i) {put(n>=100?'1':'0');if(n>=100) n-=100;}
        number();
    }
}
void app_mod_ui_end(void) {if(active) {position(0,11);active=0;}}
