#include "jre8emu/terminal.h"
#include <string.h>

/* Independently written bounded ANSI/VT-style presentation. Behavioral
 * reference: xterm control-sequence documentation, recorded in DEVICE_REFERENCES.
 * This implements the contract in README, not a complete xterm/Unicode engine. */
static unsigned minimum(unsigned a,unsigned b) { return a<b?a:b; }
static emu_terminal_cell blank(const emu_terminal *t)
{ emu_terminal_cell c={' ',t->fg,t->bg,t->attributes}; return c; }
static void erase(emu_terminal *t,unsigned row,unsigned first,unsigned end)
{
    unsigned col; emu_terminal_cell c=blank(t);
    for(col=first;col<end;++col) t->cells[row][col]=c;
}
void emu_terminal_init(emu_terminal *t)
{
    unsigned row; memset(t,0,sizeof *t); t->fg=t->saved_fg=7; t->bottom=EMU_TERM_ROWS-1;
    t->autowrap=t->cursor_visible=true;
    for(row=0;row<EMU_TERM_ROWS;++row) erase(t,row,0,EMU_TERM_COLS);
}
static void scroll_up(emu_terminal *t,unsigned first,unsigned last,bool history)
{
    if(history && first==0 && last==EMU_TERM_ROWS-1) {
        unsigned slot=(t->history_head+t->history_count)%EMU_TERM_HISTORY;
        memcpy(t->history[slot],t->cells[0],sizeof t->cells[0]);
        if(t->history_count<EMU_TERM_HISTORY) ++t->history_count;
        else t->history_head=(t->history_head+1)%EMU_TERM_HISTORY;
        if(t->view_offset) t->view_offset=minimum(t->view_offset+1,EMU_TERM_HISTORY+EMU_TERM_ROWS-1);
    }
    if(last>first) memmove(t->cells[first],t->cells[first+1],(last-first)*sizeof t->cells[0]);
    erase(t,last,0,EMU_TERM_COLS);
}
static void scroll_down(emu_terminal *t,unsigned first,unsigned last)
{
    if(last>first) memmove(t->cells[first+1],t->cells[first],(last-first)*sizeof t->cells[0]);
    erase(t,first,0,EMU_TERM_COLS);
}
static void index_line(emu_terminal *t)
{
    if(t->row==t->bottom) scroll_up(t,t->top,t->bottom,true);
    else if(t->row<EMU_TERM_ROWS-1) ++t->row;
    t->wrap_pending=false;
}
static void save_cursor(emu_terminal *t)
{
    t->saved_row=t->row; t->saved_col=t->col;
    t->saved_fg=t->fg; t->saved_bg=t->bg; t->saved_attributes=t->attributes;
}
static void restore_cursor(emu_terminal *t)
{
    t->row=t->saved_row; t->col=t->saved_col;
    t->fg=t->saved_fg; t->bg=t->saved_bg; t->attributes=t->saved_attributes;
    t->wrap_pending=false;
}
static void sgr(emu_terminal *t)
{
    unsigned i;
    for(i=0;i<=t->param;++i) {
        unsigned p=t->params[i];
        if(!p) { t->fg=7; t->bg=0; t->attributes=0; }
        else if(p==1) t->attributes|=EMU_TERM_BOLD;
        else if(p==4) t->attributes|=EMU_TERM_UNDERLINE;
        else if(p==7) t->attributes|=EMU_TERM_REVERSE;
        else if(p==22) t->attributes&=(uint8_t)~EMU_TERM_BOLD;
        else if(p==24) t->attributes&=(uint8_t)~EMU_TERM_UNDERLINE;
        else if(p==27) t->attributes&=(uint8_t)~EMU_TERM_REVERSE;
        else if(p>=30 && p<=37) t->fg=(uint8_t)(p-30);
        else if(p>=40 && p<=47) t->bg=(uint8_t)(p-40);
        else if(p>=90 && p<=97) t->fg=(uint8_t)(p-90+8);
        else if(p>=100 && p<=107) t->bg=(uint8_t)(p-100+8);
        else if(p==39) t->fg=7;
        else if(p==49) t->bg=0;
        else if(p==38 || p==48) {
            if(i+2<=t->param && t->params[i+1]==5) i+=2;
            else if(i+4<=t->param && t->params[i+1]==2) i+=4;
        }
    }
}
static void command(emu_terminal *t,uint8_t byte)
{
    unsigned p=t->params[0],n=p?p:1,i;
    if(t->private_mode) {
        if(byte=='h' || byte=='l') for(i=0;i<=t->param;++i) {
            if(t->params[i]==25) t->cursor_visible=byte=='h';
            if(t->params[i]==7) { t->autowrap=byte=='h'; t->wrap_pending=false; }
        }
        return;
    }
    if(byte!='m') t->wrap_pending=false;
    switch(byte) {
    case 'A': t->row=t->row>n?t->row-n:0; break;
    case 'B': t->row=minimum(t->row+n,EMU_TERM_ROWS-1); break;
    case 'C': t->col=minimum(t->col+n,EMU_TERM_COLS-1); break;
    case 'D': t->col=t->col>n?t->col-n:0; break;
    case 'G': t->col=minimum(n-1,EMU_TERM_COLS-1); break;
    case 'd': t->row=minimum(n-1,EMU_TERM_ROWS-1); break;
    case 'H': case 'f': t->row=minimum(n-1,EMU_TERM_ROWS-1);
        t->col=minimum(t->params[1]?t->params[1]-1:0,EMU_TERM_COLS-1); break;
    case 'J':
        if(p==3) { t->history_count=t->history_head=t->view_offset=0; break; }
        if(p==0 || p==2) { erase(t,t->row,p==2?0:t->col,EMU_TERM_COLS);
            for(i=t->row+1;i<EMU_TERM_ROWS;++i) erase(t,i,0,EMU_TERM_COLS); }
        if(p==1 || p==2) { erase(t,t->row,0,p==2?EMU_TERM_COLS:t->col+1);
            for(i=0;i<t->row;++i) erase(t,i,0,EMU_TERM_COLS); } break;
    case 'K': if(p==0 || p==2) erase(t,t->row,p==2?0:t->col,EMU_TERM_COLS);
        if(p==1 || p==2) erase(t,t->row,0,p==2?EMU_TERM_COLS:t->col+1);
        break;
    case '@': n=minimum(n,EMU_TERM_COLS-t->col);
        memmove(t->cells[t->row]+t->col+n,t->cells[t->row]+t->col,(EMU_TERM_COLS-t->col-n)*sizeof t->cells[0][0]);
        erase(t,t->row,t->col,t->col+n); break;
    case 'P': n=minimum(n,EMU_TERM_COLS-t->col);
        memmove(t->cells[t->row]+t->col,t->cells[t->row]+t->col+n,(EMU_TERM_COLS-t->col-n)*sizeof t->cells[0][0]);
        erase(t,t->row,EMU_TERM_COLS-n,EMU_TERM_COLS); break;
    case 'L': case 'M':
        if(t->row>=t->top && t->row<=t->bottom) {
            for(i=0;i<minimum(n,t->bottom-t->row+1);++i) {
                if(byte=='L') scroll_down(t,t->row,t->bottom); else scroll_up(t,t->row,t->bottom,false);
            }
        }
        break;
    case 'S': case 'T':
        for(i=0;i<minimum(n,t->bottom-t->top+1);++i) {
            if(byte=='S') scroll_up(t,t->top,t->bottom,true); else scroll_down(t,t->top,t->bottom);
        }
        break;
    case 'r': { unsigned bottom=t->params[1]?t->params[1]:EMU_TERM_ROWS;
        if(n<bottom && bottom<=EMU_TERM_ROWS) { t->top=n-1; t->bottom=bottom-1; t->row=t->col=0; } break; }
    case 's': save_cursor(t); break;
    case 'u': restore_cursor(t); break;
    case 'm': sgr(t); break;
    default: break;
    }
}
void emu_terminal_write(emu_terminal *t,uint8_t byte)
{
    if(byte==27 && t->escape!=3 && t->escape!=4) { t->escape=1; return; }
    if(t->escape==3) { if(byte==7) t->escape=0; else if(byte==27) t->escape=4; return; }
    if(t->escape==4) { t->escape=byte=='\\'?0:3; return; }
    if(t->escape==5) { t->escape=0; return; }
    if(t->escape==1) {
        t->escape=0;
        if(byte=='[') { t->escape=2; memset(t->params,0,sizeof t->params); t->param=0; t->private_mode=t->invalid=false; }
        else if(byte==']' || byte=='P' || byte=='^' || byte=='_') t->escape=3;
        else if(byte=='(' || byte==')' || byte=='*' || byte=='+' || byte=='%' || byte=='#' || byte==' ') t->escape=5;
        else if(byte=='7') save_cursor(t);
        else if(byte=='8') restore_cursor(t);
        else if(byte=='D' || byte=='E') { index_line(t); if(byte=='E') t->col=0; }
        else if(byte=='M') { if(t->row==t->top) scroll_down(t,t->top,t->bottom); else if(t->row) --t->row; }
        else if(byte=='c') emu_terminal_init(t);
        return;
    }
    if(t->escape==2) {
        if(byte>='0' && byte<='9') { if(!t->invalid) t->params[t->param]=minimum(65535,t->params[t->param]*10+byte-'0'); }
        else if(byte==';') { if(t->param<7) ++t->param; else t->invalid=true; }
        else if(byte=='?' && t->param==0 && t->params[0]==0) t->private_mode=true;
        else if(byte>=0x40 && byte<=0x7e) { if(!t->invalid) command(t,byte); t->escape=0; }
        else t->invalid=true;
        return;
    }
    if(byte=='\r') { t->col=0; t->wrap_pending=false; }
    else if(byte=='\n' || byte=='\v' || byte=='\f') index_line(t);
    else if(byte=='\b') { if(t->col) --t->col; t->wrap_pending=false; }
    else if(byte=='\t') { t->col=minimum((t->col+8)&~7u,EMU_TERM_COLS-1); t->wrap_pending=false; }
    else if(byte>=32 && byte!=127) {
        emu_terminal_cell c={byte,t->fg,t->bg,t->attributes};
        if(t->wrap_pending) { t->col=0; index_line(t); }
        t->cells[t->row][t->col]=c;
        if(t->col<EMU_TERM_COLS-1) ++t->col; else t->wrap_pending=t->autowrap;
    }
}
static unsigned view_first(const emu_terminal *t,unsigned rows)
{ return t->history_count+(t->row>=rows?t->row+1-rows:0); }
void emu_terminal_scroll(emu_terminal *t,int lines,unsigned rows)
{
    unsigned maximum; if(!rows || rows>EMU_TERM_ROWS) rows=EMU_TERM_ROWS;
    maximum=view_first(t,rows); t->view_offset=minimum(t->view_offset,maximum);
    if(lines>=0) t->view_offset+=minimum((unsigned)lines,maximum-t->view_offset);
    else { unsigned back=(unsigned)(-(lines+1))+1; t->view_offset=back>=t->view_offset?0:t->view_offset-back; }
}
const emu_terminal_cell *emu_terminal_line(const emu_terminal *t,unsigned rows,unsigned row)
{
    unsigned first,logical;
    if(!rows || rows>EMU_TERM_ROWS || row>=rows) return NULL;
    first=view_first(t,rows); logical=first-minimum(first,t->view_offset)+row;
    if(logical<t->history_count) return t->history[(t->history_head+logical)%EMU_TERM_HISTORY];
    logical-=t->history_count; return logical<EMU_TERM_ROWS?t->cells[logical]:NULL;
}
