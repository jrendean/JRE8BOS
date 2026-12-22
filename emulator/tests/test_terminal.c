#include "jre8emu/terminal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
static void send(emu_terminal *t,const char *text)
{ while(*text) emu_terminal_write(t,(uint8_t)*text++); }
static void test_screen(emu_terminal *t)
{
    unsigned i;
    emu_terminal_init(t); send(t,"ABC\rZ\nQ");
    CHECK(t->cells[0][0].ch=='Z' && t->cells[0][1].ch=='B' && t->cells[1][1].ch=='Q');
    send(t,"\033[1;2H\033[K"); CHECK(t->cells[0][0].ch=='Z' && t->cells[0][1].ch==' ');
    send(t,"\033[2;2HABCD\033[2;4H\033[1K");
    CHECK(t->cells[1][3].ch==' ' && t->cells[1][4].ch=='D');
    send(t,"\033[2J"); CHECK(t->row==1 && t->col==3 && t->cells[1][4].ch==' ');
    send(t,"\033[H"); for(i=0;i<80;++i) emu_terminal_write(t,'X');
    CHECK(t->row==0 && t->col==79 && t->wrap_pending);
    send(t,"\033[0m"); CHECK(t->wrap_pending);
    send(t,"\r\nY"); CHECK(t->row==1 && t->col==1 && t->cells[1][0].ch=='Y');
    send(t,"\033[H"); for(i=0;i<81;++i) emu_terminal_write(t,'A');
    CHECK(t->row==1 && t->col==1 && t->cells[1][0].ch=='A');
    send(t,"\033[?7l\033[1;80HAB"); CHECK(t->cells[0][79].ch=='B' && t->row==0 && !t->wrap_pending);
    send(t,"\033[?25l"); CHECK(!t->cursor_visible); send(t,"\033[?25h"); CHECK(t->cursor_visible);
    emu_terminal_init(t); send(t,"ABCDE\033[1;3H\033[2@XY");
    CHECK(t->cells[0][2].ch=='X' && t->cells[0][4].ch=='C');
    send(t,"\033[1;3H\033[2P"); CHECK(t->cells[0][2].ch=='C' && t->cells[0][4].ch=='E');
}
static void test_attributes_regions(emu_terminal *t)
{
    emu_terminal_init(t); send(t,"\033[1;4;7;31;44mX\033[0mY");
    CHECK(t->cells[0][0].fg==1 && t->cells[0][0].bg==4 && t->cells[0][0].attributes==7);
    CHECK(t->cells[0][1].fg==7 && t->cells[0][1].bg==0 && !t->cells[0][1].attributes);
    send(t,"\033[3;4H\0337\033[20;40H\0338Z"); CHECK(t->cells[2][3].ch=='Z');
    send(t,"\033[38;5;31mQ"); CHECK(t->cells[2][4].fg==7); /* unsupported extended color is consumed */
    send(t,"\033[2;4r\033[1;1HA\033[2;1HB\033[3;1HC\033[4;1HD\r\nE");
    CHECK(t->cells[0][0].ch=='A' && t->cells[1][0].ch=='C' && t->cells[2][0].ch=='D' && t->cells[3][0].ch=='E');
    CHECK(!t->history_count);
    send(t,"\033[2;1H\033M"); CHECK(t->cells[1][0].ch==' ' && t->cells[2][0].ch=='C');
    send(t,"\033[2;1H\033[M"); CHECK(t->cells[1][0].ch=='C' && !t->history_count);
}
static void test_history(emu_terminal *t)
{
    unsigned i; uint8_t before;
    emu_terminal_init(t);
    for(i=0;i<600;++i) { emu_terminal_write(t,(uint8_t)('A'+i%26)); send(t,"\r\n"); }
    CHECK(t->history_count==512 && t->row==29);
    emu_terminal_scroll(t,INT_MAX,10); CHECK(emu_terminal_line(t,10,0)->ch=='A'+59%26);
    emu_terminal_scroll(t,INT_MIN,10); CHECK(!t->view_offset && emu_terminal_line(t,10,0)->ch=='A'+591%26);
    emu_terminal_scroll(t,100,10); before=emu_terminal_line(t,10,0)->ch;
    send(t,"X\r\n"); CHECK(emu_terminal_line(t,10,0)->ch==before);
    send(t,"\033[3J"); CHECK(!t->history_count && !t->view_offset);
    CHECK(!emu_terminal_line(t,0,0) && !emu_terminal_line(t,10,10));
}
static void test_parser_bounds(emu_terminal *t)
{
    unsigned i; uint32_t random=1;
    emu_terminal_init(t);
    send(t,"\033[99999999999999999999;999999999999999H"); CHECK(t->row==29 && t->col==79);
    send(t,"\033[1;2;3;4;5;6;7;8;9H\033[HZ"); CHECK(t->cells[0][0].ch=='Z');
    send(t,"\033]title\007X\033(BY"); CHECK(t->cells[0][1].ch=='X' && t->cells[0][2].ch=='Y');
    for(i=0;i<200000;++i) {
        random=random*1664525u+1013904223u; emu_terminal_write(t,(uint8_t)(random>>24));
        CHECK(t->row<30 && t->col<80 && t->top<t->bottom && t->bottom<30 && t->param<8);
        CHECK(t->history_count<=512 && t->history_head<512);
    }
}
int main(void)
{
    emu_terminal *t=malloc(sizeof *t); CHECK(t);
    test_screen(t); test_attributes_regions(t); test_history(t); test_parser_bounds(t); free(t);
    puts("PASS: terminal cursor/erase/wrap, attributes, margins, bounded history and malformed-sequence recovery"); return 0;
}
