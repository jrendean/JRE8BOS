#include "app_common.h"
#include "app_terminal.h"
#include "app_platform_vera.h"
static void serial(const char* p) { while(*p) app_terminal_serial(*p++); }
static void number(unsigned char n) {
    if(n>=10) app_terminal_serial((char)('0'+n/10));
    app_terminal_serial((char)('0'+n%10));
}
void app_terminal_goto(unsigned char x,unsigned char y) {
    serial("\033["); number(y+1); app_terminal_serial(';'); number(x+1); app_terminal_serial('H');
    app_vera_goto(x,y);
}
void app_terminal_begin(void) {
    serial("\033[?1049h\033[2J\033[H\033[?25l"); app_vera_clear();
}
void app_terminal_end(void) {
    serial("\033[0m\033[?25h\033[?1049l"); app_vera_clear();
}
void app_terminal_putc(char c) { app_terminal_serial(c); app_vera_putc(c); }
void app_terminal_puts(const char* p) { while(*p) app_terminal_putc(*p++); }
void app_terminal_cursor(unsigned char x,unsigned char y,unsigned char visible) {
    unsigned int address;
    unsigned char ctrl=app_platform_vera_read_reg(5);
    app_platform_vera_write_reg(5,0);
    address=((unsigned int)app_platform_vera_read_reg(14)<<9)+(unsigned int)y*256+(unsigned int)x*2+1;
    app_platform_vera_write_reg(0,(unsigned char)address);
    app_platform_vera_write_reg(1,(unsigned char)(address>>8));
    app_platform_vera_write_reg(2,0);
    app_platform_vera_write_reg(3,visible?0xF0:0x0F);
    app_platform_vera_write_reg(5,ctrl);
    app_terminal_goto(x,y); serial(visible?"\033[?25h":"\033[?25l");
}
