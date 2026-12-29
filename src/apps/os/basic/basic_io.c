#include "basic_io.h"
#include "basic_value.h"
#include "basic_string.h"
#include "basic_read.h"
#include <string.h>


/* Source scans use the mailbox value; resolved READ targets survive string
 * commits in separate, bounded flat scratch. No evaluator stack survives. */
#ifdef JRE8BOS_APP
#define line basic_string_buffer
#else
/* Native fixtures may have wider integers/padding; retain the same counts. */
static char line[BASIC_LINE_BYTES];
basic_read_state basic_read_work;
#endif
static const char* spaces(const char* p) { while(*p==' ' || *p=='\t') ++p; return p; }
#define upper basic_upper
#define letter basic_letter
static unsigned char keyword(const char** cursor,const char* text) {
    const char* p=basic_token(spaces(*cursor),text);
    if(!p) return 0;
    *cursor=p; return 1;
}
static void output(basic* b,const char* p) { while(*p) b->host.putc(*p++); }

#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
static void call_statement(register basic* b,unsigned char request) {
    basic_call_frame* frame; unsigned int target=0,destination;
    unsigned char returning=(unsigned char)(request==BASIC_REQUEST_RETURN),sub=1;
    int choice;
    basic_spaces(b);
    if(request==BASIC_REQUEST_ON) {
        choice=basic_expression(b); if(b->error) return;
        if(choice<0 || choice>255) { b->error=BASIC_RANGE; return; }
        if(basic_word(b,"GOTO")) sub=0;
        else if(!basic_word(b,"GOSUB")) { b->error=BASIC_SYNTAX; return; }
        for(;;) {
            destination=basic_line_number(b); if(b->error) return;
            if(--choice==0) target=destination;
            basic_spaces(b);
            if(*b->cursor!=',') break;
            ++b->cursor;
        }
    } else if(!returning || !basic_boundary(b->cursor)) {
        target=basic_line_number(b); if(b->error) return;
    }
    basic_spaces(b);
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    if(returning) {
        if(!b->call_count) { b->error=BASIC_RETURN; return; }
        frame=&b->calls[--b->call_count];
        b->for_count=frame->for_depth;
        if(target) b->jump=target;
        else { b->pc=frame->resume; b->flow=1; }
    } else {
        if(!target) return;
        if(!sub) { b->jump=target; return; }
        if(b->call_count==BASIC_CALL_DEPTH) { b->error=BASIC_STACK; return; }
        frame=&b->calls[b->call_count++];
        frame->resume.row=*b->cursor==':'?b->pc.row:b->next_row;
        frame->resume.column=*b->cursor==':'?(unsigned char)(b->cursor-b->text+1):0;
        frame->for_depth=b->for_count; b->jump=target;
    }
}
#ifdef JRE8BOS_APP
#define LOOP_ONE 0x81000000UL
#define LOOP_EXPRESSION basic_result
#else
#define LOOP_ONE 1
#define LOOP_EXPRESSION basic_expression
#endif
static void for_statement(register basic* b) {
    basic_number start,limit,step=LOOP_ONE; unsigned char variable,i; basic_for_frame* frame;
    basic_spaces(b); variable=(unsigned char)(basic_upper(*b->cursor)-'A');
    if(variable>=26) { b->error=BASIC_SYNTAX; return; }
    ++b->cursor; basic_spaces(b);
    if(*b->cursor!='=') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor; start=LOOP_EXPRESSION(b);
    if(b->error) return;
    if(!basic_word(b,"TO")) { b->error=BASIC_SYNTAX; return; }
    limit=LOOP_EXPRESSION(b); if(b->error) return;
    if(basic_word(b,"STEP")) step=LOOP_EXPRESSION(b);
    if(b->error) return;
    basic_spaces(b); if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }

    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    for(i=0;i<b->for_count;++i) if(b->loops[i].variable==variable) { b->error=BASIC_LOOP; return; }
    if(b->for_count==BASIC_FOR_DEPTH) { b->error=BASIC_STACK; return; }
#ifdef JRE8BOS_APP
    if(b->host.math->integer_name[variable]) {
        int n;
        b->error=b->host.math->integer(start,&n); if(b->error) return;
        start=b->host.math->number(n);
        b->error=b->host.math->integer(limit,&n); if(b->error) return;
        limit=b->host.math->number(n);
        b->error=b->host.math->integer(step,&n); if(b->error) return;
        step=b->host.math->number(n);
    }
    if(!step) { b->error=BASIC_RANGE; return; }
    b->host.math->scalars[variable]=start;
    if(b->host.math->order(start,limit)==((step&0x00800000UL)?-1:1))
#else
    if(!step) { b->error=BASIC_RANGE; return; }
    b->variables[variable]=start;
    if(step>0?start>limit:start<limit)
#endif
    { b->pending=(unsigned char)(BASIC_PENDING_SKIP+variable); return; }
    frame=&b->loops[b->for_count++];
    frame->resume.row=*b->cursor==':'?b->pc.row:b->next_row;
    frame->resume.column=*b->cursor==':'?(unsigned char)(b->cursor-b->text+1):0;
    frame->variable=variable; frame->limit=limit; frame->step=step; frame->call_depth=b->call_count;
}
/* Parse a single field, never an expression. Both callers check the remaining
 * delimiter. INPUT retries malformed fields, READ reports Bad DATA. */
#ifdef JRE8BOS_APP
static unsigned char numeric_field(basic* b,const char** cursor,basic_number* value) {
    const char* saved=b->cursor;
    const char* p=spaces(*cursor);
    unsigned char negative=(unsigned char)(*p=='-');
    if(negative || *p=='+') ++p;
    b->cursor=p;
    *value=b->host.math->literal(b);
    *cursor=spaces(b->cursor);
    b->cursor=saved;
    if(b->error) { b->error=BASIC_OK; return 0; }
    if(negative && *value) *value^=0x00800000UL;
    return 1;
}
#else
#define numeric_field(b,cursor,value) integer_field(cursor,value)
static unsigned char integer_field(const char** cursor,int* value) {
    /* INPUT/DATA require a signed integer with at least one digit. Their
     * callers validate the tail and choose retry vs Bad DATA. VAL deliberately
     * permits a numeric prefix; line references instead reject signs and zero. */
    const char* p=spaces(*cursor); unsigned int n=0,d; unsigned char negative=0;
    if(*p=='+' || *p=='-') { negative=(unsigned char)(*p=='-'); ++p; }
    if(*p<'0' || *p>'9') return 0;
    do {
        d=(unsigned int)(*p++-'0');
        if(n>3276 || (n==3276 && d>(negative?8U:7U))) return 0;
        n=n*10+d;
    } while(*p>='0' && *p<='9');
    if(negative) *value=n==32768U?(-32767-1):-(int)n; else *value=(int)n;
    *cursor=spaces(p); return 1;
}
#endif
static void input(basic* b) {
    const char* p=spaces(b->cursor); const char* prompt=0; unsigned char size=0,overflow,string_variable=255;
    unsigned int n,limit;
    basic_target target; basic_string_target string_target;
    int key; basic_number value;
    if(*p=='"') {
        prompt=++p;
        while(*p && *p!='"') { ++size; ++p; }
        if(*p!='"') { b->error=BASIC_SYNTAX; return; }
        p=spaces(p+1); if(*p!=';') { b->error=BASIC_SYNTAX; return; } ++p;
    }
    p=spaces(p); b->cursor=p;
    if(letter(*p) && p[1]=='$') {
        string_variable=0; if(!basic_string_target_parse(b,&string_target)) return;
    } else if(!basic_parse_target(b,&target)) return;
    p=spaces(b->cursor);
    if(!basic_boundary(p)) { b->error=BASIC_SYNTAX; return; }
    b->cursor=spaces(p);
    if(!b->host.key) { b->error=BASIC_UNSUPPORTED; return; }
    limit=string_variable==255?BASIC_LINE_BYTES-1:255U;
    for(;;) {
        for(n=0;n<size;++n) b->host.putc(prompt[n]);
        output(b,"? "); n=overflow=0;
        if(b->error) return;
        for(;;) {
            key=b->host.key(); if(key<0) continue;
            if(key=='\n' && b->input_cr) { b->input_cr=0; continue; }
            b->input_cr=0;
            if(key==3) { b->host.putc('\n'); b->error=BASIC_BREAK; return; }
            if(key=='\r' || key=='\n') { b->input_cr=(unsigned char)(key=='\r'); break; }
            if(key==8 || key==127 || key==21) {
                if(n) { --n; output(b,"\b \b"); }
                if(key==21) { while(n) { --n; output(b,"\b \b"); } overflow=0; }
            } else if((key>=32 && key<=126) || key=='\t') {
                if(n<limit) { basic_string_buffer[n++]=(char)key; b->host.putc((char)key); }
                else overflow=1;
            }
        }
        b->host.putc('\n'); basic_string_buffer[n]=0; p=basic_string_buffer;
        if(!overflow && string_variable!=255) { basic_string_stage(b,&string_target,n,1,255,0); return; }
        if(!overflow && numeric_field(b,&p,&value) && !*p) {
            basic_value_set(b,&target,value);
#ifdef JRE8BOS_APP
            if(b->error==BASIC_RANGE) b->error=BASIC_OK;
            else return;
#else
            return;
#endif
        }
        output(b,"? Redo from start\n");
    }
}
static unsigned char record(basic* b,basic_source_read read,unsigned int row,unsigned int* next) {
    unsigned int n=b->used-row,i;
    if(n>BASIC_LINE_BYTES) n=BASIC_LINE_BYTES;
    if(!read(b,b->active,row,line,n)) { b->error=BASIC_IO; return 0; }
    for(i=0;i<n;++i) if(line[i]=='\n') { line[i]=0; *next=row+i+1; return 1; }
    b->error=BASIC_BAD_DATA; return 0;
}
static const char* body(const char* p) {
    p=spaces(p); while(*p>='0' && *p<='9') ++p; return spaces(p);
}
/* Lexical zero-trip scan belongs with FOR setup and its existing source reader.
 * Inspect control tokens in IF clauses without evaluating skipped expressions. */
static void skip_loop(register basic* b,basic_source_read read,unsigned char variable) {
    unsigned int row=*b->cursor==':'?b->pc.row:b->next_row,next,nesting=1;
    unsigned char column=*b->cursor==':'?(unsigned char)(b->cursor-b->text+1):0;
    const char* p;
    while(row<b->used) {
        if(!record(b,read,row,&next)) return;
        if(column) p=line+column; else p=body(line);
        while(*p) {
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return; }
            if(*p=='"') { ++p; while(*p && *p!='"') ++p; if(*p) ++p; continue; }
            if(letter(*p)) {
                if(keyword(&p,"REM")) break;
                if(keyword(&p,variable==BASIC_WHILE_FRAME?"WHILE":"FOR")) { ++nesting; continue; }
                if(keyword(&p,variable==BASIC_WHILE_FRAME?"WEND":"NEXT")) {
                    if(--nesting==0) {
                        p=spaces(p);
                        if(variable!=BASIC_WHILE_FRAME && letter(*p)) {
                            if(upper(*p++)!=(char)('A'+variable)) { b->error=BASIC_LOOP; return; }
                        }
                        p=spaces(p); if(!basic_boundary(p)) { b->error=BASIC_SYNTAX; return; }
                        b->pc.row=*p==':'?row:next;
                        b->pc.column=*p==':'?(unsigned char)(p-line+1):0;
                        b->flow=1; return;
                    }
                    continue;
                }
                do { ++p; } while(letter(*p) || (*p>='0' && *p<='9') || *p=='$');
            } else ++p;
        }
        row=next; column=0;
    }
    b->error=variable==BASIC_WHILE_FRAME?BASIC_WHILE_ERROR:BASIC_LOOP;
}
/* WHILE re-enters the original keyword so the engine fetches unmodified
 * source and reevaluates prepared expressions on each iteration. */
static void while_statement(register basic* b,basic_source_read read,unsigned char closing) {
    basic_for_frame* frame;
    unsigned char column;
    basic_number condition;
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    if(closing) {
        basic_spaces(b);
        if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
        if(!b->for_count) goto unmatched;
        frame=&b->loops[b->for_count-1];
        if(frame->variable!=BASIC_WHILE_FRAME || frame->call_depth!=b->call_count) goto unmatched;
        --b->for_count;
        b->pc=frame->resume; b->flow=1; return;
    }
    /* The engine consumes spaces after the dispatch keyword. */
    column=(unsigned char)(b->cursor-b->text);
    while(column && (b->text[column-1]==' ' || b->text[column-1]=='\t')) --column;
    column-=5; /* WHILE */
    condition=LOOP_EXPRESSION(b); basic_spaces(b);
    if(b->error) return;
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    if(!condition) { skip_loop(b,read,BASIC_WHILE_FRAME); return; }
    if(b->for_count==BASIC_FOR_DEPTH) { b->error=BASIC_STACK; return; }
    frame=&b->loops[b->for_count++];
    frame->variable=BASIC_WHILE_FRAME; frame->call_depth=b->call_count;
    frame->resume.row=b->pc.row; frame->resume.column=column;
    return;
unmatched: b->error=BASIC_WHILE_ERROR;
}
static const char* skip(const char* p) {
    unsigned char quoted=0;
    while(*p) {
        if(*p=='"') quoted=(unsigned char)!quoted;
        if(!quoted && (*p==':' || basic_token(p,"THEN") || basic_token(p,"ELSE"))) break;
        ++p;
    }
    return p;
}
static unsigned char data_next(basic* b,basic_source_read read,basic_number* value,unsigned char string) {
    const char *p,*start; unsigned int next; unsigned char quoted;
    while(b->data.row<b->used) {
        if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return 0; }
        if(!record(b,read,b->data.row,&next)) return 0;
        if(b->data.column) p=line+b->data.column;
        else p=body(line);
        for(;;) {
            if(b->data_active) {
                p=spaces(p); quoted=(unsigned char)(*p=='"');
                if(quoted) {
                    start=++p; while(*p && *p!='"') ++p;
                    if(*p!='"') goto bad;
                    *value=(int)(p-start); p=spaces(p+1);
                    if(string) memmove(basic_string_buffer,start,(unsigned int)*value);
                } else if(!numeric_field(b,&p,value)) goto bad;
                if(*p!=',' && !basic_boundary(p)) goto bad;
                if(quoted!=string) { b->error=BASIC_TYPE; return 0; }
                if(*p==',') { b->data.column=(unsigned char)(p-line+1); return 1; }
                b->data_active=0;
                if(*p==':') b->data.column=(unsigned char)(p-line+1);
                else if(basic_token(p,"ELSE")) b->data.column=(unsigned char)(p-line+4);
                else { b->data.row=next; b->data.column=0; }
                return 1;
            }
            p=spaces(p); if(!*p || keyword(&p,"REM")) break;
            if(keyword(&p,"DATA")) { b->data_active=1; b->data.column=(unsigned char)(p-line); continue; }
            p=skip(p); if(!*p) break;
            if(*p==':') ++p;
            else if(!keyword(&p,"THEN")) (void)keyword(&p,"ELSE");
        }
        b->data.row=next; b->data.column=0;
    }
    b->error=BASIC_OUT_DATA; return 0;
bad: b->error=BASIC_BAD_DATA; return 0;
}
static void read_values(basic* b,basic_source_read read,unsigned char resume) {
    basic_string_target* t; basic_target target; basic_number value;
    /* Resolve all destinations once, before consuming DATA or assigning. */
    if(!resume) {
        basic_read_work.count=basic_read_work.index=0;
        for(;;) {
            if(basic_read_work.count==BASIC_LINE_BYTES/2) { b->error=BASIC_SYNTAX; return; }
            t=&basic_read_work.targets[basic_read_work.count++]; basic_spaces(b);
            if(letter(*b->cursor) && b->cursor[1]=='$') {
                if(!basic_string_target_parse(b,t)) return;
            } else {
                if(!basic_parse_target(b,&target)) return;
                t->selector=target.offset; t->records=target.variable;
            }
            basic_spaces(b); if(*b->cursor!=',') break; ++b->cursor;
        }
        if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    }
    while(basic_read_work.index<basic_read_work.count) {
        t=&basic_read_work.targets[basic_read_work.index];
        if(!data_next(b,read,&value,(unsigned char)(t->records>=26))) return;
        ++basic_read_work.index;
        if(t->records>=26) {
            basic_string_stage(b,t,(unsigned int)value,1,255,BASIC_STRING_READ); return;
        }
        target.offset=t->selector; target.variable=(unsigned char)t->records;
        basic_value_set(b,&target,value); if(b->error) return;
    }
}
static void restore(basic* b,basic_source_read read) {
    const char* p=spaces(b->cursor); unsigned int target=0,row=0,next,n;
    if(!basic_boundary(p)) {
        b->cursor=p; target=basic_line_number(b); if(b->error) return;
        p=b->cursor;
    }
    if(!basic_boundary(p)) { b->error=BASIC_SYNTAX; return; } b->cursor=spaces(p);
    if(target) {
        while(row<b->used) {
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return; }
            if(!record(b,read,row,&next)) return;
            p=spaces(line); n=0; while(*p>='0' && *p<='9') n=n*10+(unsigned int)(*p++-'0');
            if(n==target) break; row=next;
        }
        if(row==b->used) { b->error=BASIC_MISSING_LINE; return; }
    }
    b->data.row=row; b->data.column=b->data_active=0;
}
/* Resolve both references against the original values before either write.
 * A callback failure publishing the second cell rolls back the first. */
static void swap_statement(register basic* b) {
    basic_target left,right;
    basic_number first,second;
    if(!basic_parse_target(b,&left)) return;
    basic_spaces(b);
    if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor;
    if(!basic_parse_target(b,&right)) return;
    basic_spaces(b);
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
#ifdef JRE8BOS_APP
    if(b->host.math->integer_name[left.variable]!=b->host.math->integer_name[right.variable]) {
        b->error=BASIC_TYPE; return;
    }
#endif
    first=basic_value_get(b,&left); if(b->error) return;
    second=basic_value_get(b,&right); if(b->error || first==second) return;
    basic_value_set(b,&left,second); if(b->error) return;
    basic_value_set(b,&right,first);
    if(b->error) basic_value_set(b,&left,first);
}
static void led_statement(basic* b) {
    int index=basic_expression(b),value;
    basic_spaces(b);
    if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor; value=basic_expression(b);
    if(index<1 || index>2 || value<0 || value>1) b->error=BASIC_RANGE;
    if(!b->error && (!b->host.led || !b->host.led((unsigned int)index,(unsigned int)value)))
        b->error=BASIC_UNSUPPORTED;
}
void basic_io_execute(basic* b,basic_source_read read) {
    unsigned char request=b->request; b->request=0;
    if(request==BASIC_REQUEST_LIST) {
        unsigned int first=0,last=32767,at=0,next,n;
        const char* end;
        basic_spaces(b);
        if(*b->cursor && *b->cursor!='-') {
            first=last=basic_line_number(b); basic_spaces(b);
        }
        if(*b->cursor=='-') {
            ++b->cursor; basic_spaces(b);
            last=*b->cursor?basic_line_number(b):32767;
            basic_spaces(b);
        }
        if(b->error) return;
        if(*b->cursor) { b->error=BASIC_SYNTAX; return; }
        end=b->cursor;
        while(at<b->used) {
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; break; }
            if(!record(b,read,at,&next)) break;
            b->cursor=line; n=basic_line_number(b);
            if(b->error || n>last) break;
            if(n>=first) { output(b,line); b->host.putc('\n'); }
            at=next;
        }
        b->cursor=end; return;
    }
    if(request==BASIC_REQUEST_INPUT) input(b);
    else if(request==BASIC_REQUEST_READ || request==BASIC_REQUEST_READ_MORE)
        read_values(b,read,(unsigned char)(request==BASIC_REQUEST_READ_MORE));
    else if(request==BASIC_REQUEST_RESTORE) restore(b,read);
    else if(request==BASIC_REQUEST_DIM) { b->request=BASIC_REQUEST_DIMENSION; return; }
    else if(request==BASIC_REQUEST_FOR) {
        for_statement(b);
        if(!b->error && b->pending>=BASIC_PENDING_SKIP) {
            unsigned char variable=(unsigned char)(b->pending-BASIC_PENDING_SKIP);
            b->pending=0; skip_loop(b,read,variable);
        }
    }

    else if(request==BASIC_REQUEST_GOSUB || request==BASIC_REQUEST_RETURN || request==BASIC_REQUEST_ON)
        call_statement(b,request);
    else if(request==BASIC_REQUEST_WHILE || request==BASIC_REQUEST_WEND)
        while_statement(b,read,(unsigned char)(request==BASIC_REQUEST_WEND));
    else if(request==BASIC_REQUEST_SWAP) swap_statement(b);
    else if(request==BASIC_REQUEST_LED) led_statement(b);
#ifndef BASIC_IO_MODULE
    else if(request==BASIC_REQUEST_DEVICE) { b->error=BASIC_SYNTAX; return; }
    else if(request==BASIC_REQUEST_PREPARE) { b->request=request; basic_string_execute(b); return; }
    else if(request>=BASIC_REQUEST_COMMIT) { b->request=request; basic_memory_execute(b); return; }
    else if(request>=BASIC_REQUEST_PRINT) { b->request=request; basic_string_execute(b); return; }
#endif
    else b->error=BASIC_UNSUPPORTED;
    if(!b->error && !basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
}
