#include "vi.h"
#include <string.h>
/* Editing policy only: logical offsets refer to the shared bank-backed gap
 * buffer. VI_SAVE yields to the fixed frontend, which owns file replacement
 * and code-overlay restoration; this module never calls FAT or terminal I/O. */
unsigned int vi_line_start(vi_state* v,unsigned int at) {
    while(at && app_text_get(&v->text,at-1)!='\n') --at;
    return at;
}
unsigned int vi_line_end(vi_state* v,unsigned int at) {
    unsigned int length=app_text_length(&v->text);
    while(at<length && app_text_get(&v->text,at)!='\n') ++at;
    return at;
}
static void vertical(vi_state* v,unsigned char down) {
    unsigned int start=vi_line_start(v,v->cursor),column=v->cursor-start,end;
    if(down) {
        start=vi_line_end(v,v->cursor);
        if(start==app_text_length(&v->text)) return;
        ++start;
    } else {
        if(!start) return;
        start=vi_line_start(v,start-1);
    }
    end=vi_line_end(v,start);
    v->cursor=start+(column>end-start?end-start:column);
}
static unsigned char command(vi_state* v) {
    v->command_mode=0;
    if(!strcmp(v->command,"q!")) return VI_QUIT;
    if(!strcmp(v->command,"q")) {
        if(!v->dirty) return VI_QUIT;
        strcpy(v->message,"Unsaved changes; :w to save or :q! to discard");
    } else if(!strcmp(v->command,"w") || !strcmp(v->command,"wq")) {
        v->quit_after_save=(unsigned char)(v->command[1]=='q');
        return VI_SAVE;
    } else strcpy(v->message,"Commands: :w  :q  :q!  :wq");
    return VI_EDIT;
}
static void insert(vi_state* v,unsigned char c) {
    if(app_text_insert(&v->text,v->cursor,c)) { ++v->cursor; v->dirty=1; }
    else strcpy(v->message,v->text.fault?"Storage error":"Document full (32767 bytes)");
}
unsigned char vi_key(vi_state* v,int key) {
    unsigned int start,end,length=app_text_length(&v->text);
    if(key==27 || key==3) {
        v->insert=v->command_mode=v->pending_d=0; v->message[0]=0; return VI_EDIT;
    }
    v->message[0]=0;
    if(v->command_mode) {
        if(key=='\r' || key=='\n') return command(v);
        if(key==8 || key==127) {
            if(v->command_length) v->command[--v->command_length]=0;
            else v->command_mode=0;
        } else if(key>=32 && key<127 && v->command_length<sizeof v->command-1) {
            v->command[v->command_length++]=(char)key; v->command[v->command_length]=0;
        }
        return VI_EDIT;
    }
    if(key>=256 && key<=259) {
        if(key>=258) vertical(v,(unsigned char)(key==259));
        if(key==256 && v->cursor) --v->cursor;
        if(key==257 && v->cursor<length) ++v->cursor;
        return VI_EDIT;
    }
    if(v->insert) {
        if(key==8 || key==127) {
            if(v->cursor && app_text_delete(&v->text,v->cursor-1,1)) { --v->cursor; v->dirty=1; }
        } else if(key=='\r' || key=='\n') insert(v,'\n');
        else if(key=='\t' || (key>=32 && key<127)) insert(v,(unsigned char)key);
        return VI_EDIT;
    }
    if(v->pending_d) {
        v->pending_d=0;
        if(key=='d') {
            start=vi_line_start(v,v->cursor); end=vi_line_end(v,start);
            if(end<length) ++end;
            if(app_text_delete(&v->text,start,end-start)) { v->cursor=start; v->dirty=1; }
            return VI_EDIT;
        }
    }
    switch(key) {
        case 'h': if(v->cursor) --v->cursor; break;
        case 'l': if(v->cursor<length) ++v->cursor; break;
        case 'k': vertical(v,0); break;
        case 'j': vertical(v,1); break;
        case '0': v->cursor=vi_line_start(v,v->cursor); break;
        case '$': v->cursor=vi_line_end(v,v->cursor); break;
        case 'g': v->cursor=0; break;
        case 'G': v->cursor=length; break;
        case 'i': v->insert=1; break;
        case 'a': if(v->cursor<vi_line_end(v,v->cursor)) ++v->cursor; v->insert=1; break;
        case 'I': v->cursor=vi_line_start(v,v->cursor); v->insert=1; break;
        case 'A': v->cursor=vi_line_end(v,v->cursor); v->insert=1; break;
        case 'o': v->cursor=vi_line_end(v,v->cursor); insert(v,'\n'); v->insert=1; break;
        case 'O': v->cursor=vi_line_start(v,v->cursor); start=v->cursor; insert(v,'\n');
                  if(v->cursor>start) --v->cursor; v->insert=1; break;
        case 'x': if(v->cursor<length && app_text_delete(&v->text,v->cursor,1)) v->dirty=1; break;
        case 'd': v->pending_d=1; break;
        case ':': v->command_mode=1; v->command_length=0; v->command[0]=0; break;
        default: break;
    }
    return VI_EDIT;
}
