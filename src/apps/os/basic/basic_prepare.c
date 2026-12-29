#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
#include "basic_string.h"
#include "basic_value.h"
#include <string.h>

/* The engine only detects a possible string-dependent numeric expression.
 * The value overlay owns parsing; READY prevents a false positive from yielding
 * the same unchanged statement indefinitely. Stored source is never modified. */
#ifndef BASIC_STRING_MODULE
unsigned char basic_needs_prepare(register basic* b) {
    const char* saved=b->cursor; const char* p;
#ifdef BASIC_ENGINE
    const char* start; unsigned char kind;
#endif
    if(b->pending==BASIC_PENDING_READY) { b->pending=0; return 0; }
    (void)basic_word(b,"LET"); basic_spaces(b);
    p=b->cursor; b->cursor=saved;
    /* These statements already evaluate every operand in BASICSTR. */
    if(basic_token(p,"REM") || basic_token(p,"DATA") || basic_token(p,"PRINT") || basic_token(p,"TEXT") || basic_token(p,"SPRLOAD") ||
       (basic_letter(*p) && p[1]=='$') || basic_token(p,"MID$")) return 0;
    /* INPUT prompts and destination names are not numeric expressions. */
    if(basic_word(b,"INPUT")) {
        basic_spaces(b); p=b->cursor;
        if(*p=='"') { ++p; while(*p && *p!='"') ++p; if(*p) ++p; }
        while(*p && *p!='(' && *p!=':') ++p;
    } else p=saved;
    b->cursor=saved;
    for(;*p && *p!=':';++p) {
        if((unsigned char)*p==BASIC_INLINE_NUMBER || (unsigned char)*p==BASIC_INLINE_SINGLE) { p+=BASIC_INLINE_SIZE(p)-1; continue; }
        if(*p=='$' || *p=='"') return 1;
        if(basic_letter(*p) && basic_letter(p[1])) {
            if(basic_token(p,"THEN") || basic_token(p,"ELSE")) break;
#ifdef BASIC_ENGINE
            start=p;
#endif
            ++p; while(basic_letter(p[1])) ++p;
            if(p[1]=='(') {
#ifdef BASIC_ENGINE
                b->cursor=start; kind=basic_input_kind(b); b->cursor=saved;
                if(kind<5 || !(saved[1]=='=' ||
                   (basic_upper(*saved)=='I' && basic_upper(saved[1])=='F'))) return 1;
#else
                return 1;
#endif
            }
        }
    }
    return 0;
}
#endif
#ifndef BASIC_ENGINE
void basic_inline_number(char* target,const char* end,int value,unsigned char depth) {
    unsigned int encoded=(unsigned int)value;
    *target++=BASIC_INLINE_NUMBER; *target++=(char)encoded; *target++=(char)(encoded>>8);
    *target++=(char)depth;
    while(target<end) *target++=' ';
}
#if !defined(BASIC_STRING_MODULE) || defined(BASIC_EXT_MODULE)
/* Target mode: 0=ordinary expression, 1=DIM bounds, 2=READ list. */
static unsigned char next_value(const char** scan,unsigned char dimension) {
    register const char* p=*scan;
    const char *start,*q; unsigned char kind;
    while(*p && *p!=':') {
        if((unsigned char)*p==BASIC_INLINE_NUMBER || (unsigned char)*p==BASIC_INLINE_SINGLE) { p+=BASIC_INLINE_SIZE(p); continue; }
        if(*p=='(' && basic_string_start(p)) { *scan=p; return 5; }
        if(*p=='"') { *scan=p; return 4; }
        if(basic_letter(*p)) {
            if(basic_token(p,"THEN") || basic_token(p,"ELSE")) break;
            start=p;
            do { ++p; } while(basic_letter(*p) || (*p>='0' && *p<='9') || *p=='$');
            kind=0;
            if(p[-1]=='$') {
                q=start; while(q>*scan && (q[-1]==' ' || q[-1]=='\t')) --q;
                if(dimension && q>*scan && q[-1]==',') continue;
                if(dimension==2 && q==*scan) continue;
                *scan=start; return 4;
            }
            q=start; kind=basic_numeric_function(&q);
            q=p; while(*q==' ' || *q=='\t') ++q;
            /* Bare RND is too short for a six-byte prepared value. */
#ifdef JRE8BOS_APP
            if(kind==11) continue;
#endif
            if(kind && *q=='(') { *scan=start; return (unsigned char)(kind|128); }
            continue;
        }
        ++p;
    }
    *scan=p; return 0;
}
void basic_prepare(register basic* b) {
    const char* start=b->cursor; const char* p=start; const char* end;
    unsigned char kind,dimension=0; basic_number value;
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
    } else if(basic_word(b,"READ")) { dimension=2; p=b->cursor; }
    else if(basic_word(b,"LINE") && basic_word(b,"INPUT")) { dimension=2; p=b->cursor; }
    else if(basic_word(b,"DIM")) { dimension=1; p=b->cursor; }
    else p=start;
    for(;;) {
        if(dimension==1) {
            while(*p && *p!='(' && *p!=':') ++p;
            if(*p!='(') break; ++p;
        }
        while((kind=next_value(&p,dimension))!=0) {
            b->cursor=p; b->depth=b->eval_peak=1;
            if(kind==5 && !basic_string_value(b) && !b->error) { ++p; b->depth=0; continue; }
            if(kind&128) {
                /* Keep the numeric-return branches explicit for cc65. */
                (void)basic_numeric_function(&b->cursor);
                value=basic_string_number(b,(unsigned char)(kind&127));
            } else value=(basic_number)basic_string_compare(b);
            b->depth=0;
            if(b->error) goto done;
            end=b->cursor;
#ifdef JRE8BOS_APP
            /* Even VAL("") and ABS(0) occupy six source bytes. Comparisons
             * such as ""="" still need the compact signed token. */
            if(kind&128) {
                char* out=(char*)p;
                *out=BASIC_INLINE_SINGLE;
                memcpy(out+1,&value,4);
                out[5]=(char)(BASIC_DEPTH-b->eval_peak+1);
                out+=6; while(out<end) *out++=' ';
            } else
#endif
            basic_inline_number((char*)p,end,(int)value,(unsigned char)(BASIC_DEPTH-b->eval_peak+1));
            p=end;
            /* A following DIM declaration is outside the completed bound. */
            if(dimension==1) {
                const char* q=p;
                while(*q==' ' || *q=='\t' || *q==')') ++q;
                if(*q==',') { p=q+1; break; }
            }
        }
        if(dimension!=1 || !kind) break;
    }
done:
    b->cursor=start;
}
#endif
#endif
