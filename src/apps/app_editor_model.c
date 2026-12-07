#include "app_editor.h"
#include <string.h>
/* Shared editing transactions. Bank I/O always uses the session's low scratch;
 * a register/history limit is checked before any destructive text change. */
static unsigned char error(app_editor_state* s,const char* text) {strcpy(s->message,text);return 0;}
#ifndef APP_EDITOR_DEFER
static unsigned char work(app_editor_state* s,unsigned int at,unsigned char n,unsigned char write) {
    if(s->work && s->work(s->work_context,s->work_base+at,s->text.scratch,n,write)) return 1;
    return error(s,"History storage error");
}
static unsigned char slice(app_editor_state* s,unsigned int at,unsigned int n,unsigned int destination) {
    unsigned int done=0;unsigned char i,chunk;int c;
    while(done<n) {
        if(!(done&255) && s->checkpoint && s->checkpoint(s)) return error(s,"Cancelled");
        chunk=n-done>APP_TEXT_CHUNK?APP_TEXT_CHUNK:(unsigned char)(n-done);
        for(i=0;i<chunk;++i) {c=app_text_get(&s->text,at+done+i);if(c<0) return error(s,"Storage error");s->text.scratch[i]=(unsigned char)c;}
        if(!work(s,destination+done,chunk,1)) return 0;done+=chunk;
    }
    return 1;
}
static unsigned char begin(app_editor_state* s,unsigned int at,unsigned int removed) {
    if(removed>APP_EDITOR_SLOT_BYTES) return error(s,"Change exceeds undo limit (1024 bytes)");
    s->group=s->undo.valid=0;
    if(removed && !slice(s,at,removed,(unsigned int)s->slot*APP_EDITOR_SLOT_BYTES)) return 0;
    s->undo.at=at;s->undo.added=0;s->undo.removed=removed;s->undo.cursor=s->cursor;
    s->undo.dirty=s->dirty;s->undo.valid=1;return 1;
}
#endif
unsigned int app_editor_line_start(app_editor_state* s,unsigned int at) {
    while(at && app_text_get(&s->text,at-1)!='\n') --at;return at;
}
unsigned int app_editor_line_end(app_editor_state* s,unsigned int at) {
    unsigned int length=app_text_length(&s->text);
    while(at<length && app_text_get(&s->text,at)!='\n') ++at;return at;
}
void app_editor_vertical(app_editor_state* s,unsigned char down) {
    unsigned int start=app_editor_line_start(s,s->cursor),column=s->cursor-start,end;
    if(down) {start=app_editor_line_end(s,s->cursor);if(start==app_text_length(&s->text)) return;++start;}
    else {if(!start) return;start=app_editor_line_start(s,start-1);}
    end=app_editor_line_end(s,start);s->cursor=start+(column>end-start?end-start:column);
}
unsigned char app_editor_insert(app_editor_state* s,unsigned char c) {
    if(s->text.fault) return error(s,"Storage error");
    if(app_text_length(&s->text)==s->text.capacity) return error(s,"Document full (32767 bytes)");
#ifdef APP_EDITOR_DEFER
    if(s->cursor!=s->text.gap_start) {
        s->action=APP_EDITOR_INSERT;s->action_reg=c;s->action_flag=0;return 1;
    }
#endif
    if(!s->group || !s->undo.valid || s->cursor<s->undo.at || s->cursor>s->undo.at+s->undo.added)
    {
#ifdef APP_EDITOR_DEFER
        s->undo.at=s->cursor;s->undo.added=s->undo.removed=0;s->undo.cursor=s->cursor;
        s->undo.dirty=s->dirty;s->undo.valid=1;
#else
        if(!begin(s,s->cursor,0)) return 0;
#endif
    }
    if(!app_text_insert(&s->text,s->cursor,c)) return error(s,"Storage error");
    ++s->undo.added;++s->cursor;s->group=s->dirty=1;s->repaint=2;return 1;
}
#ifndef APP_EDITOR_DEFER
unsigned char app_editor_copy(app_editor_state* s,unsigned int at,unsigned int n,unsigned char reg,unsigned char lines) {
    unsigned int destination;
    if(!n) return error(s,"Nothing to copy");
    if(reg>=APP_EDITOR_REGISTERS || n>APP_EDITOR_SLOT_BYTES) return error(s,"Register limit (1024 bytes)");
    destination=(unsigned int)(reg+2)*APP_EDITOR_SLOT_BYTES;s->reg_length[reg]=0;
    if(!slice(s,at,n,destination)) return 0;
    s->reg_length[reg]=n;s->reg_line[reg]=lines;s->last_register=reg;strcpy(s->message,"Copied");return 1;
}
unsigned char app_editor_delete(app_editor_state* s,unsigned int at,unsigned int n,unsigned char reg,unsigned char lines) {
    if(!n) return 1;
    if(s->text.fault) return error(s,"Storage error");
    if(n>APP_EDITOR_SLOT_BYTES) return error(s,"Change exceeds undo limit (1024 bytes)");
    if(reg!=255 && !app_editor_copy(s,at,n,reg,lines)) return 0;
    if(!begin(s,at,n) || !app_text_delete(&s->text,at,n)) return error(s,"Storage error");
    s->cursor=at;s->dirty=1;s->repaint=1;return 1;
}
#endif
unsigned char app_editor_backspace(app_editor_state* s) {
    if(!s->cursor) return 1;
    if(s->group && s->undo.valid && s->cursor>s->undo.at && s->cursor<=s->undo.at+s->undo.added) {
        if(!app_text_delete(&s->text,s->cursor-1,1)) return error(s,"Storage error");
        --s->cursor;--s->undo.added;s->repaint=2;
        if(!s->undo.added && !s->undo.removed) {s->dirty=s->undo.dirty;s->undo.valid=s->group=0;}
        return 1;
    }
    return app_editor_delete(s,s->cursor-1,1,255,0);
}
#ifndef APP_EDITOR_DEFER
unsigned char app_editor_undo_change(app_editor_state* s) {
    unsigned int done=0,at=s->undo.at;unsigned char n;
    s->group=0;if(!s->undo.valid) return error(s,"Nothing to undo");
    s->undo.valid=0;
    if(!app_text_delete(&s->text,at,s->undo.added)) return error(s,"Storage error");
    s->dirty=1; /* A later transfer failure must never hide a partial undo. */
    if(!app_text_move_gap(&s->text,at)) return error(s,"Storage error");
    while(done<s->undo.removed) {
        n=s->undo.removed-done>APP_TEXT_CHUNK?APP_TEXT_CHUNK:(unsigned char)(s->undo.removed-done);
        if(!work(s,(unsigned int)s->slot*APP_EDITOR_SLOT_BYTES+done,n,0) || !app_text_insert_scratch(&s->text,n)) {
            s->dirty=1;return error(s,"Undo storage error");
        }
        done+=n;
    }
    s->cursor=s->undo.cursor;s->dirty=s->undo.dirty;s->repaint=1;strcpy(s->message,"Undone");return 1;
}
static unsigned char emit(app_editor_state* s,unsigned char c) {
    if(!app_text_insert(&s->text,s->undo.at+s->undo.added,c)) return error(s,"Storage error");
    ++s->undo.added;s->dirty=1;return 1;
}
unsigned char app_editor_paste(app_editor_state* s,unsigned char reg,unsigned char before,unsigned int repeat) {
    unsigned int at,removed=0,length=app_text_length(&s->text),n,done,r;unsigned long total;
    unsigned char chunk,prefix=0,suffix=0;
    if(!reg) reg=s->last_register;
    if(reg>=APP_EDITOR_REGISTERS || !(n=s->reg_length[reg])) return error(s,"Register empty");
    at=s->cursor;
    if(before==2 && s->marked) {
        if(s->mark<at) {removed=at-s->mark;at=s->mark;}else removed=s->mark-at;
    } else if(s->reg_line[reg]) {
        at=before?app_editor_line_start(s,at):app_editor_line_end(s,at);
        if(!before) {if(at<length) ++at;else if(length && app_text_get(&s->text,length-1)!='\n') prefix=1;}
        if(!work(s,(unsigned int)(reg+2)*APP_EDITOR_SLOT_BYTES+n-1,1,0)) return 0;
        suffix=(unsigned char)(s->text.scratch[0]!='\n');
    } else if(!before && at<length) ++at;
    total=(unsigned long)(n+suffix)*repeat+prefix;
    if(!repeat || total>(unsigned int)(s->text.capacity-length+removed)) return error(s,"Document full (32767 bytes)");
    if(!begin(s,at,removed) || !app_text_delete(&s->text,at,removed)) return 0;
    if(removed) s->dirty=1;
    if(!app_text_move_gap(&s->text,at)) return 0;
    if(prefix && !emit(s,'\n')) return 0;
    for(r=0;r<repeat;++r) {
        for(done=0;done<n;done+=chunk) {
            chunk=n-done>APP_TEXT_CHUNK?APP_TEXT_CHUNK:(unsigned char)(n-done);
            if(!work(s,(unsigned int)(reg+2)*APP_EDITOR_SLOT_BYTES+done,chunk,0) || !app_text_insert_scratch(&s->text,chunk)) {
                s->dirty=1;return error(s,"Paste storage error; undo retained");
            }
            s->undo.added+=chunk;s->dirty=1;
        }
        if(suffix && !emit(s,'\n')) return 0;
    }
    s->cursor=s->reg_line[reg]?at+prefix:at+s->undo.added-1;s->marked=0;s->repaint=1;return 1;
}

#endif
