#include "app_editor.h"
#include "app_common.h"
#include "app_terminal.h"
#include "app_overlay.h"
#include <string.h>
#ifdef APP_EDITOR_MODELESS
#define WIDTH 80
#define ROWS 21
#define ORIGIN 2
#else
#define WIDTH 78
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
static unsigned char panel_left,panel_right,panel_color,panel_span;
#ifdef _Z80
static char title_path[OS_PATH_MAX];
static unsigned char title_dirty;
#endif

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
#ifdef APP_EDITOR_MODELESS
/* Borrow 80 nonbanked feedback bytes for a full shadow row, restoring feedback
 * from disjoint flat scratch before return. Painting never reenters itself. */
#define feedback_backup ((char*)(APP_OVERLAY_SCRATCH+256))
static unsigned char read_row(unsigned char y) {
    memcpy(feedback_backup,display->message,WIDTH);
    return display->work(display->work_context,display->work_base+APP_EDITOR_WORK_BYTES+(unsigned int)y*WIDTH,
        (unsigned char*)display->message,WIDTH,0);
}
static void restore_feedback(void) {memcpy(display->message,feedback_backup,WIDTH);}
#endif
void app_editor_screen_row(unsigned char y,const char* text) {
    unsigned char x=0,writing=0;char c;
#ifdef APP_EDITOR_MODELESS
    unsigned char read_ok,changed=0,style,style_changed,attribute,limit=WIDTH;
    if(panel_span) {x=panel_left;limit=panel_right;text+=x;}
#ifdef _Z80
    char* shown=display->message+x;
#define SHADOW_CELL (*shown)
#else
#define SHADOW_CELL (display->message[x])
#endif
    read_ok=read_row(y);if(!valid[y]) read_ok=0;
    style=panel_right?panel_left+2+(panel_color==0x61?80:0):1;
    /* Panel spans have a fixed color until their style tag changes. Document
     * selection can change its right edge without changing the left tag. */
    style_changed=(unsigned char)((valid[y]!=style)|(panel_right && !panel_span));
#endif
    while(x<
#ifdef APP_EDITOR_MODELESS
          limit
#else
          WIDTH
#endif
         ) {
        c=*text?*text++:' ';
#ifdef APP_EDITOR_MODELESS
        if(!read_ok || style_changed || SHADOW_CELL!=c) {
#else
        if(!valid[y] || surface.shown[y][x]!=c) {
#endif
            if(!writing) app_terminal_goto(x,y);
#ifdef APP_EDITOR_MODELESS
            if((unsigned char)c==219) attribute=0;
            else if(x>=panel_left && x<panel_right) attribute=panel_color;
            else if(display->command_mode>='a' && y>=2 && y<=22 && x>=9 && x<71) attribute=0xC0;
            else if((unsigned char)c>=128) attribute=0x6C;
            else if(!y) attribute=0xC0;
            else if(y==1) attribute=0xC6;
            else if(y==24) attribute=0x30;
            else attribute=0x61;
            app_terminal_style(attribute);
#endif
            app_terminal_putc(c);writing=1;
#ifdef APP_EDITOR_MODELESS
            SHADOW_CELL=c;changed=1;
#else
            surface.shown[y][x]=c;
#endif
        } else writing=0;
        ++x;
#if defined(APP_EDITOR_MODELESS) && defined(_Z80)
        ++shown;
#endif
    }
#ifdef APP_EDITOR_MODELESS
    /* A failed partial read cannot publish unknown cells outside its span. */
    valid[y]=(!changed || ((!panel_span || read_ok) && display->work(display->work_context,display->work_base+APP_EDITOR_WORK_BYTES+(unsigned int)y*WIDTH,
        (unsigned char*)display->message,WIDTH,1)))?style:0;
    restore_feedback();
#else
    valid[y]=1;
#endif
}
#undef SHADOW_CELL
#ifdef APP_EDITOR_MODELESS
void app_editor_screen_cursor(unsigned char x,unsigned char y) {old_x=x;old_y=y;}
void app_editor_screen_panel(unsigned char y,unsigned char left,unsigned char width,const char* text,unsigned char selected,unsigned char edge) {
    static const unsigned char left_edge[]={179,218,192,0,195},right_edge[]={179,191,217,0,180};
    unsigned char i,end=left+width-1;
    if(y>=25 || !width || (unsigned int)left+width>WIDTH) return;
    /* Only this rectangle is consumed. The row renderer reads the shadow once
     * and preserves untouched cells; composing a panel needs no bank read. */
    if(edge==3) {for(i=left;i<=end;++i) line[i]=(char)219;}
    else {
        for(i=left;i<=end;++i) line[i]=edge?(char)196:' ';
        line[left]=(char)left_edge[edge];line[end]=(char)right_edge[edge];
        if(selected) line[left+1]='>';
        for(i=left+2;*text && i<end-1;++i) line[i]=*text++;
    }
    line[WIDTH]=0;panel_left=left;panel_right=end+1;panel_color=selected?0x61:0xC0;
    panel_span=1;app_editor_screen_row(y,line);panel_span=panel_right=0;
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
    if(column-v->left>=78) { v->left=column-77; full=1; }
    if(full) {
        at=full==2?start:v->top;
        for(y=full==2?cy:0;y<ROWS;++y) {
            x=0; skip=v->left;
#ifdef APP_EDITOR_MODELESS
            line[x++]=(char)179;panel_left=panel_right=0;panel_color=0xC0;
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
                    else if(x<
#ifdef APP_EDITOR_MODELESS
                        WIDTH-1
#else
                        WIDTH
#endif
                    ) {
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
#ifdef APP_EDITOR_MODELESS
            while(x<WIDTH-1) line[x++]=' ';line[x++]=(char)179;
#endif
            line[x]=0; app_editor_screen_row(y+ORIGIN,line);
            if(full==2) break;
        }
    }
#ifdef APP_EDITOR_MODELESS
    panel_right=0;
#endif
#ifdef APP_EDITOR_MODELESS
#ifdef _Z80
    /* The title normally stays unchanged while typing. Avoid a mapped-bank
     * shadow read for that row; retain path/dirty checks across UI restores. */
    if(valid[1]!=1 || title_dirty!=v->dirty || strcmp(title_path,v->path)) {
        strcpy(title_path,v->path);title_dirty=v->dirty;
#endif
    memset(line,196,WIDTH);line[0]=(char)218;line[WIDTH-1]=(char)191;
    {
        const char* name=v->path[0]?(const char*)v->path:"Untitled";
        x=(unsigned char)((WIDTH-strlen(name)-4)/2);line[x++]=' ';
        while(*name) line[x++]=*name++;line[x++]=v->dirty?'*':' ';line[x]=' ';
    }
    line[WIDTH]=0;app_editor_screen_row(1,line);
#ifdef _Z80
    }
#endif
    if(!v->command_mode
#ifdef _Z80
       && (full==1 || valid[23]!=1)
#endif
      ) {
        memset(line,196,WIDTH);line[0]=(char)192;line[WIDTH-1]=(char)217;line[WIDTH]=0;
        app_editor_screen_row(23,line);
    }
    strcpy(line,v->message[0]?(const char*)v->message:help);line[75]=0;
    x=(unsigned char)strlen(line);while(x<75) line[x++]=' ';
    dec(line+75,column+1);app_editor_screen_row(24,line);
#else
    strcpy(line,v->insert?"INSERT ":"NORMAL ");
    if(v->path[0]) strcat(line,v->path);else strcat(line,"[untitled]");
    strcat(line,v->dirty?" [+] ":" ");dec(line+strlen(line),length);strcat(line," bytes");
    app_editor_screen_row(ROWS+ORIGIN,line);
    if(v->command_mode) {line[0]=(char)v->command_mode;strcpy(line+1,v->command);app_editor_screen_row(ROWS+ORIGIN+1,line);}
    else app_editor_screen_row(ROWS+ORIGIN+1,v->message[0]?(const char*)v->message:help);
#endif
    old_x=(unsigned char)(column-v->left); old_y=cy+ORIGIN;
#ifdef APP_EDITOR_MODELESS
    ++old_x;
#endif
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
#ifdef APP_EDITOR_MODELESS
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
#endif
unsigned char app_editor_screen_run(app_editor_state* v,app_editor_key_fn handler,const char* hints,void (*painter)(app_editor_state*)) {
    unsigned char result,full=1;static unsigned char previous_cr,slot;
    static unsigned int length,old_start,old_tail;int key;
    /* Long operations execute in ELIB, which installs its live callback.
     * UI transactions defer that work and must not retain an ELIB address. */
    help=hints;paint=painter;v->checkpoint=0;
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
#ifdef APP_EDITOR_MODELESS
        if(key==APP_EDITOR_SCROLL_UP || key==APP_EDITOR_SCROLL_DOWN) {
            if(!v->command_mode && !v->menu) {scroll(v,(unsigned char)(key==APP_EDITOR_SCROLL_DOWN));draw(v,1);continue;}
            if(v->command_mode!='e' && v->command_mode!='w') continue;
        }
#endif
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
