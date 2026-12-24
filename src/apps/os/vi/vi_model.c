#include "vi.h"
#include <string.h>
unsigned char app_editor_command(app_editor_state*);
static unsigned char message(vi_state* v,const char* text){strcpy(v->message,text);return VI_EDIT;}
static unsigned int lines(vi_state* v,unsigned int start,unsigned int count) {
    unsigned int end=start,length=app_text_length(&v->text);
    do {end=vi_line_end(v,end);if(end<length) ++end;else break;} while(--count);
    return end;
}
unsigned char vi_key(vi_state* v,int key) {
    unsigned int start,end,n,length=app_text_length(&v->text);unsigned long combined;unsigned char reg,had_count;
    if(key==27 || key==3) {
        v->insert=v->command_mode=v->pending_d=v->register_pending=v->selected_register=v->group=0;
        v->count=v->operator_count=0;v->message[0]=0;return VI_EDIT;
    }
    v->message[0]=0;
    if(v->command_mode) {
        if(key=='\r' || key=='\n') {
#ifdef APP_EDITOR_DEFER
            if(v->command_mode=='/' || v->command_mode=='?') {
                v->search_back=(unsigned char)(v->command_mode=='?');v->command_mode=0;
                app_editor_find(v,v->command,v->search_back);
            } else v->action=APP_EDITOR_COMMAND;
            return VI_EDIT;
#else
            return app_editor_command(v);
#endif
        }
        if(key==8 || key==127) {if(v->command_length) v->command[--v->command_length]=0;else v->command_mode=0;}
        else if(key>=32 && key<127 && v->command_length<sizeof v->command-1) {v->command[v->command_length++]=(char)key;v->command[v->command_length]=0;}
        return VI_EDIT;
    }
    if(key>=256 && key<=259) {
        v->group=0;
        if(key>=258) app_editor_vertical(v,(unsigned char)(key==259));
        if(key==256 && v->cursor) --v->cursor;
        if(key==257 && v->cursor<length) ++v->cursor;return VI_EDIT;
    }
    if(v->insert) {
        if(key==8 || key==127) app_editor_backspace(v);
        else if(key=='\r' || key=='\n') app_editor_insert(v,'\n');
        else if(key=='\t' || (key>=32 && key<127)) app_editor_insert(v,(unsigned char)key);
        return VI_EDIT;
    }
    v->group=0;
    if(v->register_pending) {
        v->register_pending=0;
        if(key=='"') v->selected_register=0;
        else if(key>='a' && key<='z') v->selected_register=(unsigned char)(key-'a'+1);
        else {v->selected_register=0;return message(v,"Registers: a-z or double quote");}
        return VI_EDIT;
    }
    if(key=='"') {v->register_pending=1;return VI_EDIT;}
    if(key>='0' && key<='9' && (key!='0' || v->count)) {
        if(v->count>99) {v->count=999;return message(v,"Count limited to 999");}
        v->count=v->count*10+(unsigned char)(key-'0');return VI_EDIT;
    }
    had_count=(unsigned char)(v->count!=0);n=v->count?v->count:1;v->count=0;reg=v->selected_register;
    if(v->pending_d) {
        if(key==v->pending_d) {
            combined=(unsigned long)n*v->operator_count;if(combined>999) combined=999;
            start=vi_line_start(v,v->cursor);end=lines(v,start,(unsigned int)combined);
            if(key=='d') app_editor_delete(v,start,end-start,reg,1);else app_editor_copy(v,start,end-start,reg,1);
            v->pending_d=v->selected_register=0;return VI_EDIT;
        }
        v->pending_d=0;
    }
    switch(key) {
        case 'h': v->cursor=n>v->cursor?0:v->cursor-n;break;
        case 'l': v->cursor=n>length-v->cursor?length:v->cursor+n;break;
        case 'k': case 'j': while(n--) app_editor_vertical(v,(unsigned char)(key=='j'));break;
        case '0': v->cursor=vi_line_start(v,v->cursor);break;
        case '$': v->cursor=vi_line_end(v,v->cursor);break;
        case 'g': v->cursor=0;break;
        case 'G': if(!had_count) v->cursor=length;else {v->cursor=0;while(--n) app_editor_vertical(v,1);}break;
        case 'i': v->insert=1;break;
        case 'a': if(v->cursor<vi_line_end(v,v->cursor)) ++v->cursor;v->insert=1;break;
        case 'I': v->cursor=vi_line_start(v,v->cursor);v->insert=1;break;
        case 'A': v->cursor=vi_line_end(v,v->cursor);v->insert=1;break;
        case 'o': v->cursor=vi_line_end(v,v->cursor);app_editor_insert(v,'\n');v->insert=1;break;
        case 'O': v->cursor=vi_line_start(v,v->cursor);start=v->cursor;app_editor_insert(v,'\n');if(v->action==APP_EDITOR_INSERT)v->action_flag=1;else if(v->cursor>start)--v->cursor;v->insert=1;break;
        case 'x': if(n>length-v->cursor)n=length-v->cursor;app_editor_delete(v,v->cursor,n,reg,0);break;
        case 'd': case 'y': v->pending_d=(unsigned char)key;v->operator_count=n;return VI_EDIT;
        case 'p': case 'P': app_editor_paste(v,reg,(unsigned char)(key=='P'),n);break;
        case 'u': app_editor_undo_change(v);break;
        case 'n': case 'N': while(n--) if(!app_editor_find(v,"",(unsigned char)(v->search_back^(key=='N')))) break;break;
        case ':': case '/': case '?': v->command_mode=(unsigned char)key;v->command_length=0;v->command[0]=0;break;
        default: break;
    }
    v->selected_register=0;return VI_EDIT;
}
