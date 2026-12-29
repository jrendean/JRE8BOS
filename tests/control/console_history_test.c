#include "console.h"
#include "commands.h"
#include "platform.h"
#include "sys_input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifdef CONSOLE_Z80_TEST
volatile unsigned int console_test_failure;
volatile unsigned char console_test_finished;
void console_test_stop(void) { for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { console_test_failure=__LINE__; console_test_stop(); } } while (0)
#endif

static sys_input_event_t events[120];
static unsigned char used, next;
static unsigned long address;
static unsigned char image[32], attributes[8];
static unsigned char image_writes;

void platform_console_init(void) {}
void vera_init(void) {}
void platform_console_putc(char c) { (void)c; }
void vera_putc(char c) { (void)c; }
unsigned char vera_get_cursor_x(void) { return 61; }
unsigned char vera_get_cursor_y(void) { return 7; }
unsigned char platform_vera_read_reg(unsigned char reg) { (void)reg; return 0x11; }
void platform_vera_write_reg(unsigned char reg, unsigned char value) {
    if (reg==0) address=(address & 0x1FF00UL)|value;
    if (reg==1) address=(address & 0x100FFUL)|((unsigned long)value<<8);
    if (reg==2) address=(address & 0xFFFFUL)|((unsigned long)(value & 1)<<16);
    if (reg==3) {
        if (address>=0x1C020UL && address<0x1C040UL) {
            image[(unsigned char)(address-0x1C020UL)]=value;
            ++image_writes;
        }
        if (address>=0x1FC08UL && address<0x1FC10UL)
            attributes[(unsigned char)(address-0x1FC08UL)]=value;
        ++address;
    }
}
void sys_input_get_event(sys_input_event_t* event) {
    assert(next<used);
    *event=events[next++];
}
static void key(sys_input_event_type_t type, char c) {
    assert(used<sizeof events/sizeof events[0]);
    events[used].type=type;events[used++].character=c;
}
static void text(const char* s) { while (*s) key(SYS_INPUT_EVENT_CHAR,*s++); }
static void read(char* buffer, int capacity, unsigned char history) {
    key(SYS_INPUT_EVENT_ENTER,0);
    if (history) console_getline_shell(buffer,capacity);
    else console_getline(buffer,capacity);
    assert(next==used);used=next=0;
}
static void line(const char* s) {
    char buffer[96];text(s);read(buffer,sizeof buffer,1);assert(!strcmp(s,buffer));
}
static unsigned char tab_calls;
unsigned char commands_complete(const char* line,unsigned char cursor) {
    (void)line; (void)cursor; ++tab_calls;
    return 0; /* Missing helper. Real COM round trips use the guest fixture. */
}
static void run(void) {
    char buffer[97];unsigned char i;
    text("abc");key(SYS_INPUT_EVENT_LEFT,0);key(SYS_INPUT_EVENT_LEFT,0);
    text("X");key(SYS_INPUT_EVENT_RIGHT,0);key(SYS_INPUT_EVENT_BACKSPACE,0);
    read(buffer,96,0);assert(!strcmp(buffer,"aXc"));
    assert(image_writes==32);
    for(i=0;i<32;++i) assert(image[i]==(unsigned char)(i>=24 && i<28 ? 255 : 0));
    assert(attributes[6]==0); /* Enter hides the cursor. */
    line("alpha");line("alph");line("gamma");line("delta");line("delta");
    key(SYS_INPUT_EVENT_UP,0);key(SYS_INPUT_EVENT_UP,0);
    read(buffer,96,0); /* History disabled must ignore arrows. */
    assert(!buffer[0]);
    key(SYS_INPUT_EVENT_UP,0);key(SYS_INPUT_EVENT_UP,0);
    read(buffer,96,1);assert(!strcmp(buffer,"gamma")); /* duplicate delta suppressed */
    text("draft");key(SYS_INPUT_EVENT_LEFT,0);key(SYS_INPUT_EVENT_LEFT,0);
    key(SYS_INPUT_EVENT_UP,0);key(SYS_INPUT_EVENT_DOWN,0);text("!");
    read(buffer,96,1);assert(!strcmp(buffer,"dra!ft")); /* draft and cursor restored */
    for(i=0;i<10;++i) key(SYS_INPUT_EVENT_UP,0);
    read(buffer,96,1);assert(!strcmp(buffer,"gamma")); /* oldest retained, bounded */
    line("TYPE ONE");line("DIR");line("type two");line("CD OS");
    text("ty");key(SYS_INPUT_EVENT_UP,0);key(SYS_INPUT_EVENT_UP,0);
    key(SYS_INPUT_EVENT_UP,0);
    read(buffer,96,1);assert(!strcmp(buffer,"TYPE ONE"));
    text("ty");key(SYS_INPUT_EVENT_UP,0);key(SYS_INPUT_EVENT_UP,0);
    key(SYS_INPUT_EVENT_DOWN,0);read(buffer,96,1);assert(!strcmp(buffer,"TYPE ONE"));
    text("ty!!");key(SYS_INPUT_EVENT_LEFT,0);key(SYS_INPUT_EVENT_LEFT,0);
    key(SYS_INPUT_EVENT_UP,0);key(SYS_INPUT_EVENT_DOWN,0);text("X");
    read(buffer,96,1);assert(!strcmp(buffer,"tyX!!"));
    text("missing");key(SYS_INPUT_EVENT_UP,0);text("\t");
    read(buffer,96,1);assert(!strcmp(buffer,"missing") && tab_calls==1);
    text("X\t");read(buffer,96,0);assert(!strcmp(buffer,"X\t") && tab_calls==1);
    line("abcdefghijk");
    buffer[8]='!';key(SYS_INPUT_EVENT_UP,0);read(buffer,8,1);
    assert(!strcmp(buffer,"abcdefg") && buffer[8]=='!');
    for(i=0;i<95;++i) key(SYS_INPUT_EVENT_CHAR,'Z');
    buffer[96]='!';read(buffer,96,1);
    assert(strlen(buffer)==95 && buffer[96]=='!');
    key(SYS_INPUT_EVENT_UP,0);read(buffer,96,1);assert(strlen(buffer)==95);
    /* Invalid destinations return without touching memory or requesting input. */
    console_getline_shell(0,96);buffer[0]='!';console_getline_shell(buffer,1);
    assert(buffer[0]=='!');
    assert(image_writes==32); /* initialization is one-time, not per redraw */
}
#ifdef CONSOLE_Z80_TEST
void system_main(void) { run();console_test_finished=1;console_test_stop(); }
#else
int main(void) { run();puts("PASS: console editing, history, draft cursor and sprite bytes");return 0; }
#endif
