#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
#ifdef JRE8BOS_APP
#include "basic_runtime.h"
#endif
/* During PRINT the mailbox carries value bytes, number flag (start),
 * separator (target.selector) and continuation (count). */
static void print_item(register basic* b) {
    basic_string_mail* m=&basic_string_message;
    unsigned char length=0;
    char sep='\n';
#ifdef JRE8BOS_APP
    basic_single number;
#else
    int number;
    char digits[7];
    unsigned char i;
#endif
    m->count=0; m->start=0;
    if(!basic_boundary(b->cursor)) {
        if(basic_string_value(b)==1) length=basic_string_format(b);
        else {
#ifdef JRE8BOS_APP
            number=basic_result(b);
            if(!b->error) {
                length=basic_real_format(number,basic_string_buffer);
#else
            number=basic_expression(b);
            if(!b->error) {
                length=basic_format_number(number,digits);
                for(i=0;i<length;++i) basic_string_buffer[i]=digits[length-1-i];
#endif
                m->start=1;
            }
        }
        if(b->error) return;
        basic_spaces(b);
        if(*b->cursor==',' || *b->cursor==';') {
            sep=*b->cursor++; basic_spaces(b);
            m->count=(unsigned int)!basic_boundary(b->cursor);
        }
    }
#ifdef JRE8BOS_APP
    {
        m->length=length; m->target.selector=sep;
        m->mid=BASIC_STRING_DISPLAY; b->request=BASIC_REQUEST_COMMIT; return;
    }
#else
    for(i=0;i<length;++i) b->host.putc(basic_string_buffer[i]);
    if(sep!=';') b->host.putc(sep==','?' ':'\n');
#endif
}

#ifdef JRE8BOS_APP
/* Evaluate the entire statement before touching the display. The mailbox
 * stays live until BASICFIL has consumed the command, including embedded NUL. */
static void lcd_statement(register basic* b) {
    basic_string_mail* m=&basic_string_message;
    int x,y;
    basic_single value;
    if(basic_word(b,"CLEAR")) m->mid=BASIC_LCD_CLEAR;
    else if(basic_word(b,"LOCATE")) {
        x=basic_expression(b); basic_spaces(b);
        if(b->error) return;
        if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; y=basic_expression(b);
        if(b->error) return;
        if((unsigned int)x>=20 || (unsigned int)y>=4) { b->error=BASIC_RANGE; return; }
        m->start=x; m->count=y; m->mid=BASIC_LCD_LOCATE;
    } else if(basic_word(b,"PRINT")) {
        m->mid=BASIC_LCD_PRINT;
        if(basic_string_value(b)==1) m->length=basic_string_format(b);
        else {
            value=basic_result(b);
            if(b->error) return;
            m->length=basic_real_format(value,m->value);
        }
    } else { b->error=BASIC_SYNTAX; return; }
    basic_spaces(b);
    if(!b->error && basic_boundary(b->cursor)) b->request=BASIC_REQUEST_LCD_WRITE;
    else if(!b->error) b->error=BASIC_SYNTAX;
}
#endif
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
        if(!resumed) {
            basic_spaces(b);
            if(*b->cursor=='#') { b->request=BASIC_REQUEST_OUTPUT_START; return; }
        }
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
#ifdef JRE8BOS_APP
            basic_spaces(b);
            if(*b->cursor=='#') { b->request=BASIC_REQUEST_OUTPUT_START; return; }
            if(basic_clock_needed(b,BASIC_REQUEST_PRINT)) return;
#endif
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; break; }
            basic_input_cache_reset(b->cursor);
        }
    } else {
        basic_input_cache_reset(b->cursor);
#ifndef JRE8BOS_APP
        if(request==BASIC_REQUEST_PREPARE) { basic_prepare(b); return; }
#endif
        /* The engine routes only string/MID$ targets here; numeric array
         * assignments already have their own engine request. */
#ifdef JRE8BOS_APP
        if(request==BASIC_REQUEST_LCD) { lcd_statement(b); return; }
#endif
        if(request==BASIC_REQUEST_ASSIGN) basic_string_assign(b);
        else b->error=BASIC_UNSUPPORTED;
    }
    basic_spaces(b);
    if(!b->error && !basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
}
