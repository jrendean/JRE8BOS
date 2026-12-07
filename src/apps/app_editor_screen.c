#include "app_editor.h"
#include "app_common.h"
#include "app_terminal.h"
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
static char line[WIDTH+1];
/* The shadow survives library transitions, so only changed runs are sent. */
static struct {char shown[ROWS+2+ORIGIN][WIDTH];} surface;
static unsigned char valid[ROWS+2+ORIGIN];
static const char* help;
static void (*paint)(app_editor_state*);
#ifdef APP_EDITOR_MODELESS
static const char* prompt_label(unsigned char mode) {
    switch(mode) {
    case 'e':return "Open: ";case 'w':return "Save as: ";case '/':return "Find: ";
    case 'Q':return "Discard all changes? Y/N: ";
    case 'D':return "Discard buffer? Y/N: ";default:return ":";
    }
}
#endif
void app_editor_screen_row(unsigned char y,const char* text) {
    unsigned char x=0,writing=0;char c;
    while(x<WIDTH) {
        c=*text?*text++:' ';
        if(!valid[y] || surface.shown[y][x]!=c) {
            if(!writing) app_terminal_goto(x,y);
            app_terminal_putc(c);writing=1;surface.shown[y][x]=c;
        } else writing=0;
        ++x;
    }
    valid[y]=1;
}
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
            if(at>length) line[x++]='~';
            else {
                while(at<length && (c=app_text_get(&v->text,at))!='\n') {
                    ++at;
                    if(skip) --skip;
                    else if(x<WIDTH) line[x++]=(char)(c=='\t'?' ':c);
                }
                ++at;
            }
            line[x]=0; app_editor_screen_row(y+ORIGIN,line);
            if(full==2) break;
        }
    }
#ifdef APP_EDITOR_MODELESS
    strcpy(line,"EDIT ");
#else
    strcpy(line,v->insert?"INSERT ":"NORMAL ");
#endif
    if(v->path[0]) strcat(line,v->path);else strcat(line,"[untitled]");
    strcat(line,v->dirty?" [+] ":" "); dec(line+strlen(line),length); strcat(line," bytes");
    app_editor_screen_row(ROWS+ORIGIN,line);
    if(v->command_mode) {
#ifdef APP_EDITOR_MODELESS
        strcpy(line,prompt_label(v->command_mode));strcat(line,v->command);
#else
        line[0]=(char)v->command_mode;strcpy(line+1,v->command);
#endif
        app_editor_screen_row(ROWS+ORIGIN+1,line);
    }
    else if(v->message[0]) app_editor_screen_row(ROWS+ORIGIN+1,v->message);
    else app_editor_screen_row(ROWS+ORIGIN+1,help);
    old_x=(unsigned char)(column-v->left); old_y=cy+ORIGIN;
    if(v->command_mode) { old_x=(unsigned char)(v->command_length+1); old_y=ROWS+ORIGIN+1; }
#ifdef APP_EDITOR_MODELESS
    if(v->command_mode) old_x=(unsigned char)(v->command_length+strlen(prompt_label(v->command_mode)));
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
unsigned char app_editor_screen_run(app_editor_state* v,app_editor_key_fn handler,const char* name,const char* hints,void (*painter)(app_editor_state*)) {
    unsigned char result,full=1;static unsigned char previous_cr,slot;
    static unsigned int length,old_start,old_tail;int key;
    help=hints;paint=painter;v->checkpoint=app_editor_checkpoint;
    if(v->operation) {
        result=v->operation;v->operation=0;
        if(result==APP_EDITOR_SAVE && !app_text_move_gap(&v->text,app_text_length(&v->text))) {
            strcpy(v->message,"Storage error: cannot save");result=APP_EDITOR_EDIT;
        }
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
    (void)name;
    if(v->resume) {v->resume=0;draw(v,v->repaint==1?1:0);}
    else {previous_cr=0;cursor_visible=0;memset(valid,0,sizeof valid);app_terminal_begin();draw(v,1);}
    for(;;) {
        if(v->key_count) {key=v->keys[v->key_head];v->key_head=(v->key_head+1)&7;--v->key_count;}
        else key=app_editor_input();
        if(key<0) continue;
        if(key=='\n' && previous_cr) {previous_cr=0;continue;}previous_cr=(unsigned char)(key=='\r');
        length=app_text_length(&v->text);slot=v->slot;
        old_start=app_editor_line_start(v,v->cursor);old_tail=length-app_editor_line_end(v,v->cursor);v->repaint=0;
        result=handler(v,key);if(v->action) {v->resume=1;return APP_EDITOR_ACTION;}
        if(result==APP_EDITOR_SAVE && (v->text.fault || !app_text_move_gap(&v->text,app_text_length(&v->text)))) {
            strcpy(v->message,"Cannot prepare save: storage error");result=APP_EDITOR_EDIT;
        }
        if(result!=APP_EDITOR_EDIT) return finish(v,result);
        full=v->repaint==1 || slot!=v->slot?1:0;
        if(!full && (v->repaint || length!=app_text_length(&v->text))) {
            full=2;
            if(old_start!=app_editor_line_start(v,v->cursor) || old_tail!=app_text_length(&v->text)-app_editor_line_end(v,v->cursor)) full=1;
        }
        draw(v,full);
    }
}
