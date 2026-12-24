#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
#ifdef JRE8BOS_APP
#include "basic_runtime.h"
#endif
/* Format once for both output paths. A full string plus its separator/newline
 * fits the existing 256-byte mailbox; no evaluator frame survives a swap. */
static void print_item(register basic* b) {
    basic_string_mail* m=&basic_string_message;
    unsigned int length=0,i; unsigned char newline=1; char digits[7]; int number;
    m->count=0;
    if(!basic_boundary(b->cursor)) {
        if(basic_string_value(b)==1) length=basic_string_format(b);
        else {
            number=basic_expression(b);
            if(!b->error) {
                length=basic_format_number(number,digits);
                for(i=0;i<length;++i) basic_string_buffer[i]=digits[length-1-i];
            }
        }
        if(b->error) return;
        basic_spaces(b);
        if(*b->cursor==',' || *b->cursor==';') {
            if(*b->cursor==',') basic_string_buffer[length++]=' ';
            ++b->cursor; basic_spaces(b); newline=0;
            m->count=(unsigned int)!basic_boundary(b->cursor);
        }
    }
    if(newline) basic_string_buffer[length++]='\n';
    m->length=length;
#ifdef JRE8BOS_APP
    if(((basic_runtime*)b)->graphics) {
        m->mid=BASIC_STRING_DISPLAY; b->request=BASIC_REQUEST_COMMIT; return;
    }
#endif
    for(i=0;i<length;++i) b->host.putc(basic_string_buffer[i]);
}
void basic_string_execute(register basic* b) {
    unsigned char request=b->request; b->request=0;
#ifndef JRE8BOS_APP
    /* Hosted direct-mode callers may pass read-only source. RND preparation
     * rewrites only this working copy; stored lines are already writable. */
    if(!b->running) {
        if(strlen(b->cursor)>=sizeof b->text) { b->error=BASIC_FULL; return; }
        memmove(b->text,b->cursor,strlen(b->cursor)+1); b->cursor=b->text;
    }
#endif
    if(request==BASIC_REQUEST_PRINT) {
        const char* next; unsigned char resumed=0;
#ifdef JRE8BOS_APP
        resumed=(unsigned char)(basic_string_message.mid==BASIC_STRING_DISPLAY_READY);
#endif
        if(!resumed) basic_input_cache_reset(b->cursor);
        for(;;) {
            if(!resumed || basic_string_message.count) {
                print_item(b);
                if(b->error || b->request) return;
                if(basic_string_message.count) continue;
            }
            resumed=0; basic_string_message.mid=0; next=b->cursor;
            if(*next++!=':') break;
            while(*next==' ' || *next=='\t') ++next;
            next=basic_token(next,"PRINT"); if(!next) break;
            b->cursor=next;
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; break; }
            basic_input_cache_reset(b->cursor);
        }
    } else {
        basic_input_cache_reset(b->cursor);
        if(request==BASIC_REQUEST_PREPARE) { basic_prepare(b); return; }
        /* The engine routes only string/MID$ targets here; numeric array
         * assignments already have their own engine request. */
        if(request==BASIC_REQUEST_ASSIGN) basic_string_assign(b);
        else b->error=BASIC_UNSUPPORTED;
    }
    basic_spaces(b);
    if(!b->error && !basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
}
