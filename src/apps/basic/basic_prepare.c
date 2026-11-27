#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
/* The engine only detects a possible string-dependent numeric expression.
 * The value overlay owns parsing; READY prevents a false positive from yielding
 * the same unchanged statement indefinitely. Stored source is never modified. */
#ifndef BASIC_STRING_MODULE
unsigned char basic_needs_prepare(basic* b) {
    const char* saved=b->cursor; const char* p; unsigned char skip;
    if(b->pending==BASIC_PENDING_READY) { b->pending=0; return 0; }
    skip=(unsigned char)(basic_word(b,"REM") || basic_word(b,"DATA") || basic_word(b,"PRINT"));
    b->cursor=saved;
    p=saved;
    /* These statements already evaluate every operand in BASICSTR. */
    if((basic_letter(*p) && p[1]=='$') || basic_word(b,"MID$")) skip=1;
    b->cursor=saved; if(skip) return 0;
    /* INPUT prompts and destination names are not numeric expressions. */
    if(basic_word(b,"INPUT")) {
        basic_spaces(b); p=b->cursor;
        if(*p=='"') { ++p; while(*p && *p!='"') ++p; if(*p) ++p; }
        while(*p && *p!='(' && *p!=':') ++p;
    } else p=saved;
    b->cursor=saved;
    for(;*p && *p!=':';++p) {
        if((unsigned char)*p==BASIC_INLINE_NUMBER) { p+=3; continue; }
        if(*p=='$' || *p=='"') return 1;
        if(basic_letter(*p) && basic_letter(p[1])) {
            ++p; while(basic_letter(p[1])) ++p;
            if(p[1]=='(') return 1;
        }
    }
    return 0;
}
#endif
#ifndef BASIC_ENGINE
static unsigned char next_value(const char** scan,unsigned char dimension) {
    const char *p=*scan,*start,*q; unsigned int n; unsigned char kind;
    while(*p && *p!=':') {
        if((unsigned char)*p==BASIC_INLINE_NUMBER) { p+=4; continue; }
        if(*p=='(' && basic_string_start(p)) { *scan=p; return 5; }
        if(*p=='"') { *scan=p; return 4; }
        if(basic_letter(*p)) {
            start=p;
            do { ++p; } while(basic_letter(*p) || (*p>='0' && *p<='9') || *p=='$');
            n=(unsigned int)(p-start); kind=0;
            if(p[-1]=='$') {
                q=start; while(q>*scan && (q[-1]==' ' || q[-1]=='\t')) --q;
                if(dimension && q>*scan && q[-1]==',') continue;
                *scan=start; return 4;
            }
            if(n==3) {
                if(basic_upper(start[0])=='L' && basic_upper(start[1])=='E' && basic_upper(start[2])=='N') kind=1;
                if(basic_upper(start[0])=='A' && basic_upper(start[1])=='S' && basic_upper(start[2])=='C') kind=2;
                if(basic_upper(start[0])=='V' && basic_upper(start[1])=='A' && basic_upper(start[2])=='L') kind=3;
            }
            q=p; while(*q==' ' || *q=='\t') ++q;
            if(kind && *q=='(') { *scan=start; return kind; }
            continue;
        }
        ++p;
    }
    *scan=p; return 0;
}
void basic_prepare(basic* b) {
    const char* start=b->cursor; const char* p=start; const char* end;
    unsigned char kind,dimension=0; int value; unsigned int encoded; char* target;
    /* String assignments are evaluated entirely by BASICSTR, including indexes
     * and MID$ arguments. INPUT's literal prompt is not a numeric operand. */
    (void)basic_word(b,"LET"); basic_spaces(b); p=b->cursor;
    if((basic_letter(*p) && p[1]=='$') || basic_word(b,"MID$")) goto done;
    b->cursor=start;
    if(basic_word(b,"INPUT")) {
        basic_spaces(b);
        if(*b->cursor=='"') {
            ++b->cursor; while(*b->cursor && *b->cursor!='"') ++b->cursor;
            if(*b->cursor) ++b->cursor;
            basic_spaces(b); if(*b->cursor==';') ++b->cursor;
        }
        basic_spaces(b); if(basic_letter(*b->cursor)) ++b->cursor;
        if(*b->cursor=='$') ++b->cursor;
        basic_spaces(b); if(*b->cursor!='(') goto done;
        p=b->cursor;
    } else if(basic_word(b,"DIM")) { dimension=1; p=b->cursor; }
    else p=start;
    for(;;) {
        if(dimension) {
            while(*p && *p!='(' && *p!=':') ++p;
            if(*p!='(') break; ++p;
        }
        while((kind=next_value(&p,dimension))!=0) {
            b->cursor=p+(kind>=4?0:3); b->depth=b->eval_peak=1;
            if(kind==5 && !basic_string_value(b) && !b->error) { ++p; b->depth=0; continue; }
            value=kind>=4?basic_string_compare(b):basic_string_number(b,kind); b->depth=0;
            if(b->error) goto done;
            end=b->cursor; target=(char*)p; encoded=(unsigned int)value;
            *target++=BASIC_INLINE_NUMBER; *target++=(char)encoded; *target++=(char)(encoded>>8);
            *target++=(char)(BASIC_DEPTH-b->eval_peak+1);
            while(target<end) *target++=' ';
            p=end;
            /* A following DIM declaration is outside the completed bound. */
            if(dimension) {
                const char* q=p;
                while(*q==' ' || *q=='\t' || *q==')') ++q;
                if(*q==',') { p=q+1; break; }
            }
        }
        if(!dimension || !kind) break;
    }
done:
    b->cursor=start;
}
#endif