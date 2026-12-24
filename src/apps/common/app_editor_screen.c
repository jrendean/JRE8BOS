#include "app_editor.h"
#include "app_common.h"
#include "app_terminal.h"
#include "app_overlay.h"
#include <string.h>
#define WIDTH 78
#ifdef APP_EDITOR_MODELESS
#define ROWS 21
#define ORIGIN 1
#else
#define ROWS 22
#define ORIGIN 0
#endif
static unsigned char old_x,old_y,cursor_visible;
/* Flat scratch is not part of a document bank. Rendering and buffer switching
 * use disjoint spans; neither operation nests or calls the module loader. */
#define line ((char*)APP_OVERLAY_SCRATCH)
/* The shadow survives library transitions, so only changed runs are sent. */
#ifdef APP_EDITOR_MODELESS
app_editor_state* app_editor_display;
#define display app_editor_display
static unsigned char panel_left,panel_right,panel_color;
static unsigned char help_visible;
typedef char screen_size_matches[(APP_EDITOR_SCREEN_BYTES==(ROWS+2+ORIGIN)*WIDTH)?1:-1];
#else
static struct {char shown[ROWS+2+ORIGIN][WIDTH];} surface;
#endif
static unsigned char valid[ROWS+2+ORIGIN];
static const char* help;
static void (*paint)(app_editor_state*);
#ifdef APP_EDITOR_MODELESS
const char* app_editor_prompt_label(unsigned char mode) {
    switch(mode) {
    case 'e':return "Open: ";case 'w':return "Save as: ";case '/':return "Find: ";
    case 'Q':return "Discard all? Y/N: ";
    case 'D':return "Discard file? Y/N: ";default:return ":";
    }
}
#endif
void app_editor_screen_row(unsigned char y,const char* text) {
    unsigned char x=0,writing=0;char c;
#ifdef APP_EDITOR_MODELESS
    unsigned char chunk=0,i=0,changed=0,read_ok=0,stored=1,attribute,style,style_changed;
#ifdef _Z80
    unsigned char* cell=display->text.scratch;
#define SHADOW_CELL (*cell)
    unsigned char blank_tail=0;
#else
#define SHADOW_CELL (display->text.scratch[i])
#endif
    unsigned int offset=display->work_base+APP_EDITOR_WORK_BYTES+(unsigned int)y*WIDTH;
#endif
#ifdef APP_EDITOR_MODELESS
    /* Fixed popup geometries restore the document before moving/resizing.
     * One style tag per row avoids storing a second attribute byte per cell. */
    style=panel_right?panel_left+2+(panel_color==0x61?80:0):1;
#ifdef _Z80
    style_changed=(unsigned char)(((valid[y]&127)!=style)|panel_right);
#else
    style_changed=(unsigned char)((valid[y]!=style)|panel_right);
#endif
#endif
    while(x<WIDTH) {
#ifdef APP_EDITOR_MODELESS
#ifdef _Z80
        /* Z80 bank-call overhead dominates short rows. Once their padding is
         * proven blank, keep that tail without another catalog/read call. */
        if(x==APP_TEXT_CHUNK && !*text) {
            blank_tail=128;if((valid[y]&128) && !style_changed) break;
        }
#endif
        /* Only the fixed low scratch can cross a mapped-bank call. Text has
         * already been assembled; rendering does not reenter gap-buffer I/O. */
        if(!i) {
            chunk=WIDTH-x>APP_TEXT_CHUNK?APP_TEXT_CHUNK:WIDTH-x;changed=0;
#ifdef _Z80
            cell=display->text.scratch;
#endif
            read_ok=valid[y] && display->work(display->work_context,offset,display->text.scratch,chunk,0);
        }
#endif
        c=*text?*text++:' ';
#ifdef APP_EDITOR_MODELESS
        if(!read_ok || style_changed || SHADOW_CELL!=(unsigned char)c) {
#else
        if(!valid[y] || surface.shown[y][x]!=c) {
#endif
            if(!writing) app_terminal_goto(x,y);
#ifdef APP_EDITOR_MODELESS
            attribute=(x>=panel_left && x<panel_right)?panel_color:(y==0 || y>=22?0xC0:0x61);
            app_terminal_style(attribute);
#endif
            app_terminal_putc(c);writing=1;
#ifdef APP_EDITOR_MODELESS
            SHADOW_CELL=(unsigned char)c;changed=1;
#else
            surface.shown[y][x]=c;
#endif
        } else writing=0;
        ++x;
#ifdef APP_EDITOR_MODELESS
#ifdef _Z80
        ++cell;
#endif
        if(++i==chunk) {
            if(changed && !display->work(display->work_context,offset,display->text.scratch,chunk,1)) stored=0;
            offset+=chunk;i=0;
        }
#endif
    }
#ifdef APP_EDITOR_MODELESS
    /* Failed cache I/O forces a repaint next time; it never changes a file. */
#ifdef _Z80
    valid[y]=stored?(style|blank_tail):0;
#else
    valid[y]=stored?style:0;
#endif
#else
    valid[y]=1;
#endif
}
#undef SHADOW_CELL
#ifdef APP_EDITOR_MODELESS
void app_editor_screen_cursor(unsigned char x,unsigned char y) {old_x=x;old_y=y;}
void app_editor_screen_panel(unsigned char y,unsigned char left,unsigned char width,const char* text,unsigned char selected,unsigned char edge) {
    static const unsigned char left_edge[]={179,218,192},right_edge[]={179,191,217};
    unsigned char i,n,x=0,end=left+width-1;
    unsigned int offset=display->work_base+APP_EDITOR_WORK_BYTES+(unsigned int)y*WIDTH;
    if(y>=24 || width<4 || (unsigned int)left+width>WIDTH) return;
    /* Compose just the popup rectangle over the current bank-backed row. */
    while(x<WIDTH) {
        n=WIDTH-x>APP_TEXT_CHUNK?APP_TEXT_CHUNK:WIDTH-x;
        if(!display->work(display->work_context,offset,display->text.scratch,n,0)) memset(display->text.scratch,' ',n);
        for(i=0;i<n;++i) line[x++]=(char)display->text.scratch[i];offset+=n;
    }
    for(i=left;i<=end;++i) line[i]=edge?(char)196:' ';
    line[left]=(char)left_edge[edge];line[end]=(char)right_edge[edge];
    if(selected) line[left+1]='>';
    for(i=left+2;*text && i<end-1;++i) line[i]=*text++;
    line[WIDTH]=0;panel_left=left;panel_right=end+1;panel_color=selected?0x61:0xC0;
    app_editor_screen_row(y,line);panel_right=0;
}
#endif
static void dec(char* out,unsigned int value) {
    char digits[6];unsigned char n=0;
    do {digits[n++]=(char)('0'+value%10);value/=10;}while(value);
    while(n) *out++=digits[--n];*out=0;
}
static void draw(app_editor_state* v,unsigned char full) {
    unsigned int start=app_editor_line_start(v,v->cursor),column=v->cursor-start;
    unsigned int at,end,length=app_text_length(&v->text),skip;
    unsigned char y,x,cy=0,found=0;
    int c;
    if(cursor_visible) app_terminal_cursor(old_x,old_y,0);
    if(v->top>start) { v->top=start; full=1; }
    at=v->top;
    for(y=0;y<ROWS;++y) {
        if(at==start) { cy=y; found=1; break; }
        end=app_editor_line_end(v,at); if(end==length) break;
        at=end+1;
    }
    if(!found) { v->top=start; cy=0; full=1; }
    if(column<v->left) { v->left=column; full=1; }
    if(column-v->left>=WIDTH) { v->left=column-WIDTH+1; full=1; }
    if(full) {
        at=full==2?start:v->top;
        for(y=full==2?cy:0;y<ROWS;++y) {
            x=0; skip=v->left;
#ifdef APP_EDITOR_MODELESS
            panel_left=panel_right=0;panel_color=0xC0;
#endif
            if(at>length) {
#ifndef APP_EDITOR_MODELESS
                line[x++]='~';
#endif
            }
            else {
                while(at<length && (c=app_text_get(&v->text,at))!='\n') {
                    ++at;
                    if(skip) --skip;
                    else if(x<WIDTH) {
#ifdef APP_EDITOR_MODELESS
                        /* at is one past this glyph: opposite sides of the
                         * two endpoints select the half-open range. */
                        if(v->marked && ((at<=v->cursor)!=(at<=v->mark))) {
                            if(!panel_right) panel_left=x;
                            panel_right=x+1;
                        }
#endif
                        line[x++]=(char)(c=='\t'?' ':c);
                    }
                }
                ++at;
            }
            line[x]=0; app_editor_screen_row(y+ORIGIN,line);
            if(full==2) break;
        }
    }
#ifdef APP_EDITOR_MODELESS
    panel_right=0;
#endif
#ifdef APP_EDITOR_MODELESS
    strcpy(line,"EDIT ");
#else
    strcpy(line,v->insert?"INSERT ":"NORMAL ");
#endif
    if(v->path[0]) strcat(line,v->path);else strcat(line,"[untitled]");
    strcat(line,v->dirty?" [+] ":" "); dec(line+strlen(line),length); strcat(line," bytes");
    app_editor_screen_row(ROWS+ORIGIN,line);
    /* Static chrome does not need bank reads for every typed character. */
#ifdef APP_EDITOR_MODELESS
    if(v->message[0]) {app_editor_screen_row(ROWS+ORIGIN+1,v->message);help_visible=0;}
    else if(!help_visible) {app_editor_screen_row(ROWS+ORIGIN+1,help);help_visible=1;}
#else
    if(v->command_mode) {
        line[0]=(char)v->command_mode;strcpy(line+1,v->command);
        app_editor_screen_row(ROWS+ORIGIN+1,line);
    }
    else if(v->message[0]) app_editor_screen_row(ROWS+ORIGIN+1,v->message);
    else app_editor_screen_row(ROWS+ORIGIN+1,help);
#endif
    old_x=(unsigned char)(column-v->left); old_y=cy+ORIGIN;
#ifndef APP_EDITOR_MODELESS
    if(v->command_mode) { old_x=(unsigned char)(v->command_length+1); old_y=ROWS+ORIGIN+1; }
#endif
    if(paint) paint(v);
    app_terminal_cursor(old_x,old_y,1); cursor_visible=1;
}
static unsigned char finish(app_editor_state* v,unsigned char result) {
    if(result==APP_EDITOR_QUIT || (result==APP_EDITOR_CLOSE && v->other.object==255)) {
        app_terminal_end();cursor_visible=0;
    }
    return result;
}
/* One line per wheel event; the gap relocates on subsequent typing. */
static void scroll(app_editor_state* v,unsigned char down) {
    unsigned int at;
    app_editor_vertical(v,down);
    if(down) {at=app_editor_line_end(v,v->top);if(at<app_text_length(&v->text)) v->top=at+1;}
    else if(v->top) v->top=app_editor_line_start(v,v->top-1);
    v->group=v->marked=0;v->repaint=1;
#ifndef APP_EDITOR_MODELESS
    v->count=v->operator_count=0;
    v->pending_d=v->register_pending=v->selected_register=0;
#endif
}
unsigned char app_editor_screen_run(app_editor_state* v,app_editor_key_fn handler,const char* hints,void (*painter)(app_editor_state*)) {
    unsigned char result,full=1;static unsigned char previous_cr,slot;
    static unsigned int length,old_start,old_tail;int key;
    help=hints;paint=painter;v->checkpoint=app_editor_checkpoint;
#ifdef APP_EDITOR_MODELESS
    display=v;
#endif
    /* Invalidate before OPEN dispatch and the deferred LOAD transition. Buffer
     * adoption/switching can overwrite repaint, but preserves this resume tag. */
    if(v->resume==2) memset(valid,0,sizeof valid);
    if(v->operation) {
        result=v->operation;v->operation=0;
        if(result!=APP_EDITOR_EDIT) {
            /* File operations stay inside the editor's terminal session. The
             * frontend restores the UI shadow cached before dispatch. */
            return finish(v,result);
        }
    }
    if(v->load_error) return APP_EDITOR_LOAD_FAILED;
    if(!v->loaded) {
        v->action=APP_EDITOR_LOAD;return APP_EDITOR_ACTION;
    }
    if(v->resume) {
        v->resume=0;
        draw(v,v->repaint==1 || v->repaint==3?1:0);
    }
    else {previous_cr=0;cursor_visible=0;memset(valid,0,sizeof valid);app_terminal_begin();draw(v,1);}
    for(;;) {
        if(v->key_count) {key=v->keys[v->key_head];v->key_head=(v->key_head+1)&7;--v->key_count;}
        else key=app_editor_input();
        if(key<0) continue;
        if(key==APP_EDITOR_SCROLL_UP || key==APP_EDITOR_SCROLL_DOWN) {
            if(!v->command_mode && !v->menu) {scroll(v,(unsigned char)(key==APP_EDITOR_SCROLL_DOWN));draw(v,1);}
            continue;
        }
#ifdef APP_EDITOR_MODELESS
        if(key==APP_EDITOR_POINTER) {
            if(old_x==(unsigned char)(v->count>>3) && old_y==(unsigned char)(v->operator_count>>4)) continue;
            if(cursor_visible) app_terminal_cursor(old_x,old_y,0);
            old_x=(unsigned char)(v->count>>3);old_y=(unsigned char)(v->operator_count>>4);
            app_terminal_cursor(old_x,old_y,1);cursor_visible=1;continue;
        }
#endif
        if(key=='\n' && previous_cr) {previous_cr=0;continue;}previous_cr=(unsigned char)(key=='\r');
        length=app_text_length(&v->text);slot=v->slot;
        old_start=app_editor_line_start(v,v->cursor);old_tail=length-app_editor_line_end(v,v->cursor);v->repaint=0;
        result=handler(v,key);if(v->action) {v->resume=1;return APP_EDITOR_ACTION;}
        if(result!=APP_EDITOR_EDIT) return finish(v,result);
        full=v->repaint==1 || slot!=v->slot?1:0;
        if(!full && (v->repaint || length!=app_text_length(&v->text))) {
            full=2;
            if(old_start!=app_editor_line_start(v,v->cursor) || old_tail!=app_text_length(&v->text)-app_editor_line_end(v,v->cursor)) full=1;
        }
        draw(v,full);
    }
}
