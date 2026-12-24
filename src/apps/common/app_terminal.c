#include "app_common.h"
#include "app_terminal.h"
#include "app_platform_vera.h"
static void serial(const char*);
#ifdef APP_EDITOR_MODELESS
static unsigned char color=0x0F,cursor_color;
void app_terminal_style(unsigned char value) {
    if(value==color) return;
    color=value;serial(value==0x30?"\033[30;46m":value==0xC6?"\033[34;47m":value==0x61 || value==0x6C?"\033[37;44m":"\033[30;47m");
}
#endif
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
#ifdef APP_EDITOR_MODELESS
    color=0x0F;
#endif
    serial("\033[?1049h\033[2J\033[H\033[?25l"); app_vera_clear();
}
void app_terminal_end(void) {
    serial("\033[0m\033[?25h\033[?1049l"); app_vera_clear();
}
void app_terminal_putc(char c) {
#ifdef APP_EDITOR_MODELESS
    /* CP437 chrome uses the installed VERA font. Keep serial ANSI readable
     * without requiring a host terminal to select that legacy code page. */
    app_terminal_serial((unsigned char)c==196?'-':(unsigned char)c==179?'|':(unsigned char)c==219?' ':(unsigned char)c>=128?'+':c);
#else
    app_terminal_serial(c);
#endif
#ifdef APP_EDITOR_MODELESS
    /* Goto already selected DATA0 with +1 stepping. Stream colored cells;
     * the next goto/cursor call synchronizes the resident logical cursor.
     * Keep all writes behind the shared unindexed-MMIO transport. */
    app_platform_vera_write_reg(3,(unsigned char)c);
    app_platform_vera_write_reg(3,color);
#else
    app_vera_putc(c);
#endif
}
void app_terminal_cursor(unsigned char x,unsigned char y,unsigned char visible) {
    unsigned int address;
    unsigned char ctrl=app_platform_vera_read_reg(5);
    app_platform_vera_write_reg(5,0);
    address=((unsigned int)app_platform_vera_read_reg(14)<<9)+(unsigned int)y*256+(unsigned int)x*2+1;
    app_platform_vera_write_reg(0,(unsigned char)address);
    app_platform_vera_write_reg(1,(unsigned char)(address>>8));
    app_platform_vera_write_reg(2,0);
#ifdef APP_EDITOR_MODELESS
    if(visible) cursor_color=app_platform_vera_read_reg(3);
    app_platform_vera_write_reg(3,visible?(unsigned char)((cursor_color<<4)|(cursor_color>>4)):cursor_color);
#else
    app_platform_vera_write_reg(3,visible?0xF0:0x0F);
#endif
    app_platform_vera_write_reg(5,ctrl);
    app_terminal_goto(x,y); serial(visible?"\033[?25h":"\033[?25l");
}
