#include "vi.h"
#include "app_common.h"
#include "app_terminal.h"
#include "app_control.h"
#include <string.h>
#define WIDTH 78
#define ROWS 22
static unsigned char old_x,old_y,cursor_visible;
static char line[WIDTH+1];
static char shown[ROWS+2][WIDTH];
static unsigned char valid[ROWS+2];
static void row(unsigned char y,const char* text) {
    unsigned char x=0,writing=0;
    char c;
    while(x<WIDTH) {
        c=*text?*text++:' ';
        if(!valid[y] || shown[y][x]!=c) {
            if(!writing) app_terminal_goto(x,y);
            app_terminal_putc(c); writing=1; shown[y][x]=c;
        } else writing=0;
        ++x;
    }
    valid[y]=1;
}
static void dec(char* out,unsigned int value) {
    char digits[6]; unsigned char n=0;
    do { digits[n++]=(char)('0'+value%10); value/=10; } while(value);
    while(n) *out++=digits[--n]; *out=0;
}
static unsigned char load(vi_state* v) {
    unsigned char handle,previous_cr=0,c;
    unsigned int got,i,n;
    fat_status_t status=app_file_open_read(v->path,&handle);
    if(status==FAT_ERR_NOTFOUND) { strcpy(v->message,"New file"); return 1; }
    if(status!=FAT_OK) return 0;
    do {
        status=app_file_read(handle,v->file_buffer,sizeof v->file_buffer,&got);
        if(status!=FAT_OK) break;
        n=0;
        for(i=0;i<got;++i) {
            c=v->file_buffer[i];
            if(c=='\n' && previous_cr) { previous_cr=0; continue; }
            previous_cr=(unsigned char)(c=='\r'); if(c=='\r') c='\n';
            if(c!='\n' && c!='\t' && (c<32 || c>126)) { status=FAT_ERR_FORMAT; break; }
            v->file_buffer[n++]=c;
        }
        if(status!=FAT_OK || n>v->text.capacity-v->text.gap_start) { status=FAT_ERR_FORMAT; break; }
        if(n && !v->text.transfer(v->text.context,v->text.gap_start,v->file_buffer,n,1)) {
            status=FAT_ERR_READ; break;
        }
        v->text.gap_start+=n;
        if(app_control_poll_abort()) { status=FAT_ERR_READ; break; }
    } while(got);
    app_file_close(handle); v->text.cache_size=0;
    return (unsigned char)(status==FAT_OK);
}
static void draw(vi_state* v,unsigned char full) {
    unsigned int start=vi_line_start(v,v->cursor),column=v->cursor-start;
    unsigned int at,end,length=app_text_length(&v->text),skip;
    unsigned char y,x,cy=0,found=0;
    int c;
    if(cursor_visible) app_terminal_cursor(old_x,old_y,0);
    if(v->top>start) { v->top=start; full=1; }
    at=v->top;
    for(y=0;y<ROWS;++y) {
        if(at==start) { cy=y; found=1; break; }
        end=vi_line_end(v,at); if(end==length) break;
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
            line[x]=0; row(y,line);
            if(full==2) break;
        }
    }
    strcpy(line,v->insert?"INSERT ":"NORMAL "); strcat(line,v->path);
    strcat(line,v->dirty?" [+] ":" "); dec(line+strlen(line),length); strcat(line," bytes");
    row(ROWS,line);
    if(v->command_mode) { line[0]=':'; strcpy(line+1,v->command); row(ROWS+1,line); }
    else if(v->message[0]) row(ROWS+1,v->message);
    else row(ROWS+1,"i insert; Esc normal; hjkl move; x/dd delete; :w :q :q! :wq");
    old_x=(unsigned char)(column-v->left); old_y=cy;
    if(v->command_mode) { old_x=(unsigned char)(v->command_length+1); old_y=ROWS+1; }
    app_terminal_cursor(old_x,old_y,1); cursor_visible=1;
}
static unsigned char run(vi_state* v) {
    os_input_event_t event;
    unsigned char result,full=1,previous_cr=0;
    unsigned int length,old_start,old_tail;
    int key;
    if(!v->loaded) {
        v->loaded=1;
        if(!load(v)) {
            app_puts("VI: cannot load file (I/O, non-ASCII, aborted, or over 32767 bytes)\n");
            v->load_error=1; return VI_QUIT;
        }
    }
    cursor_visible=0; memset(valid,0,sizeof valid); app_terminal_begin(); draw(v,1);
    for(;;) {
        if(!app_input_poll(&event)) continue;
        key=-1;
        if(app_control_event_is_abort(&event)) key=3;
        else if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR) key=event.value_lo;
        else if(event.type==INPUT_ADAPTER_MSG_KEY_NAV && event.value_lo>=1 && event.value_lo<=4)
            key=255+event.value_lo;
        if(key<0) continue;
        if(key=='\n' && previous_cr) { previous_cr=0; continue; }
        previous_cr=(unsigned char)(key=='\r');
        length=app_text_length(&v->text);
        old_start=vi_line_start(v,v->cursor); old_tail=length-vi_line_end(v,v->cursor);
        result=vi_key(v,key);
        if(result==VI_SAVE && !app_text_move_gap(&v->text,app_text_length(&v->text))) {
            strcpy(v->message,"Cannot prepare save: storage error"); result=VI_EDIT;
        }
        if(result!=VI_EDIT) {
            app_terminal_end(); cursor_visible=0; return result;
        }
        full=0;
        if(length!=app_text_length(&v->text)) {
            full=2; /* A same-line edit changes no other document rows. */
            if(old_start!=vi_line_start(v,v->cursor) ||
               old_tail!=app_text_length(&v->text)-vi_line_end(v,v->cursor)) full=1;
        }
        draw(v,full);
    }
}
const vi_api app_overlay_api={{app_overlay_store},run};
