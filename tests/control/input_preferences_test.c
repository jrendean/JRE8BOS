#include "os.h"
#include "sys_input.h"
#include <string.h>
#include <stdio.h>
/* Portable runners own their stack/vector addresses. Inject an allocated table
 * into the real loader instead of writing the hardware's fixed ABI window. */
static os_vector_table_t mock_os;
#undef os
#define os (&mock_os)
#include "../../src/sys/sys_input_preferences.c"
volatile unsigned int wheel_test_failure;
volatile unsigned char wheel_test_finished;
#define CHECK(c) do {if(!(c)){wheel_test_failure=__LINE__;return;}}while(0)
static input_adapter_message_t message;
static unsigned char ready,serial_ready;
static unsigned char data[32],present,fail_read;
static unsigned int length,opens,reads,closes;
void platform_input_adapter_init(void) {ready=serial_ready=0;}
unsigned char platform_input_adapter_ready(void) {return ready;}
void platform_input_adapter_read_message(input_adapter_message_t* event) {*event=message;ready=0;}
unsigned char platform_console_has_input(void) {return serial_ready;}
char platform_console_getc(void) {serial_ready=0;return 3;}
unsigned char platform_vera_read_reg(unsigned char reg) {(void)reg;wheel_test_failure=__LINE__;return 0;}
static fat_status_t open_file(const char* path,unsigned char* handle) {
    ++opens;
    if(strcmp(path,"/OS/WHEEL.CFG")){wheel_test_failure=__LINE__;return FAT_ERR_FORMAT;}
    if(!present) return FAT_ERR_NOTFOUND;
    *handle=3;return FAT_OK;
}
static fat_status_t read_file(unsigned char handle,unsigned char* out,unsigned int maximum,unsigned int* got) {
    unsigned int i,count;
    ++reads;*got=0;
    if(handle!=3 || maximum!=9){wheel_test_failure=__LINE__;return FAT_ERR_FORMAT;}
    if(fail_read) return FAT_ERR_READ;
    count=length<maximum?length:maximum;
    for(i=0;i<count;++i) out[i]=data[i];
    *got=count;return FAT_OK;
}
static void close_file(unsigned char handle) {if(handle!=3)wheel_test_failure=__LINE__;++closes;}
static void file(const char* text) {length=(unsigned int)strlen(text);memcpy(data,text,length);present=1;fail_read=0;}
static unsigned char delta(unsigned char value) {
    input_adapter_message_t event;
    message.type=INPUT_ADAPTER_MSG_MOUSE_WHEEL;message.device=INPUT_ADAPTER_DEV_MOUSE;
    message.value_lo=value;message.value_hi=0;ready=1;
    if(!sys_input_poll_event(&event)){wheel_test_failure=__LINE__;return 0;}
    if(message.value_lo!=value || event.value_hi || event.type!=message.type || event.device!=message.device)wheel_test_failure=__LINE__;
    return event.value_lo;
}
static void tests(void) {
    unsigned int value,before;unsigned char mode,i;input_adapter_message_t event;
    static const char* const invalid[]={"","INVER","INVERTX","INVERT   ","garbage","INVERT\r\nX"};
    static const char* const valid[]={"INVERT","invert\n","InVeRt\r\n"};
    memset((void*)os,0,sizeof *os);os->file_open_read=open_file;os->file_read=read_file;os->file_close=close_file;
    sys_input_init();CHECK(delta(255)==255);
    for(mode=0;mode<2;++mode) {
        sys_input_set_wheel_inverted(mode);
        for(value=0;value<256;++value)
            CHECK(delta((unsigned char)value)==(mode?(value==128?127:(unsigned char)(0-value)):(unsigned char)value));
    }
    message.type=INPUT_ADAPTER_MSG_MOUSE_MOVE;message.device=INPUT_ADAPTER_DEV_MOUSE;message.value_lo=255;message.value_hi=1;ready=1;
    CHECK(sys_input_poll_event(&event) && event.value_lo==255 && event.value_hi==1);
    message.type=INPUT_ADAPTER_MSG_MOUSE_WHEEL;message.device=INPUT_ADAPTER_DEV_KEYBOARD;ready=1;
    CHECK(sys_input_poll_event(&event) && event.value_lo==255 && event.value_hi==1);
    message.device=INPUT_ADAPTER_DEV_MOUSE;ready=1;
    CHECK(sys_input_poll_event(&event) && event.value_lo==255 && event.value_hi==1);
    serial_ready=1;CHECK(sys_input_poll_event(&event) && event.value_lo==3 && event.device==INPUT_ADAPTER_DEV_KEYBOARD);
    present=0;sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(delta(1)==1 && !reads && !closes);
    for(i=0;i<sizeof valid/sizeof valid[0];++i) {
        file(valid[i]);sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(delta(1)==255 && delta(255)==1);
    }
    before=opens;file("NORMAL\n");sys_input_preferences_reload();CHECK(opens==before && delta(1)==255);
    sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(delta(1)==1);
    for(i=0;i<sizeof invalid/sizeof invalid[0];++i) {
        sys_input_set_wheel_inverted(1);file(invalid[i]);sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(delta(1)==1);
    }
    file("INVERT");data[6]=0;data[7]='X';length=8;sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(delta(1)==1);
    before=closes;file("INVERT");fail_read=1;sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(closes==before+1 && delta(1)==1);
    file("INVERT");sys_input_preferences_invalidate();sys_input_preferences_reload();before=opens;
    sys_input_init();CHECK(delta(1)==1);sys_input_preferences_invalidate();sys_input_preferences_reload();CHECK(opens==before+1 && delta(1)==255);
    CHECK(reads==closes);
#ifndef WHEEL_Z80_TEST
    puts("PASS: all wheel deltas, unaffected events, bounded preferences, invalidation and file cleanup");
#endif
}
void wheel_test_stop(void) {for(;;){}}
#ifdef WHEEL_Z80_TEST
void system_main(void) {tests();wheel_test_finished=1;wheel_test_stop();}
#else
int main(void) {tests();return wheel_test_failure?1:0;}
#endif
