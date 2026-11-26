#include "basic_io.h"
#include "basic_value.h"
#include <string.h>

/* This workspace belongs to BASICIO.OVL and is discarded at every switch.
 * Live execution text, variables, DATA position and stacks remain fixed. */
static char line[BASIC_LINE_BYTES];
static basic_target targets[BASIC_LINE_BYTES/2];
static const char* spaces(const char* p) { while(*p==' ' || *p=='\t') ++p; return p; }
static char upper(char c) { return c>='a' && c<='z'?(char)(c-'a'+'A'):c; }
static unsigned char letter(char c) { c=upper(c); return (unsigned char)(c>='A' && c<='Z'); }
static unsigned char keyword(const char** cursor,const char* text) {
    const char* p=spaces(*cursor);
    while(*text && upper(*p)==*text) { ++p; ++text; }
    if(*text || letter(*p) || (*p>='0' && *p<='9') || *p=='$') return 0;
    *cursor=p; return 1;
}
static void output(basic* b,const char* p) { while(*p) b->host.putc(*p++); }
static void io_number(basic *b,int n)
{
    char digits[6]; unsigned int u,i=0;
    if(n<0) { b->host.putc('-'); u=(unsigned int)(-(n+1)); ++u; } else u=(unsigned int)n;
    do { digits[i++]=(char)('0'+u%10); u/=10; } while(u);
    while(i) b->host.putc(digits[--i]);
}
static void print_statement(basic *b)
{
    unsigned char newline=1; basic_spaces(b);
    while(*b->cursor && *b->cursor!=':') {
        if(*b->cursor=='"') {
            ++b->cursor;
            while(*b->cursor && *b->cursor!='"') b->host.putc(*b->cursor++);
            if(!*b->cursor) { b->error=BASIC_SYNTAX; return; }
            ++b->cursor;
        } else { int n=basic_expression(b); if(b->error) return; io_number(b,n); }
        basic_spaces(b); newline=1;
        if(*b->cursor!=',' && *b->cursor!=';') break;
        if(*b->cursor==',') b->host.putc(' ');
        ++b->cursor; basic_spaces(b); newline=0;
    }
    if(newline) b->host.putc('\n');
}
static unsigned char end(const char* p) { p=spaces(p); return (unsigned char)(!*p || *p==':'); }
static unsigned char integer(const char** cursor,int* value) {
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
static void input(basic* b) {
    const char* p=spaces(b->cursor); const char* prompt=0; unsigned char size=0,n,overflow;
    basic_target target;
    int key,value;
    if(*p=='"') {
        prompt=++p;
        while(*p && *p!='"') { ++size; ++p; }
        if(*p!='"') { b->error=BASIC_SYNTAX; return; }
        p=spaces(p+1); if(*p!=';') { b->error=BASIC_SYNTAX; return; } ++p;
    }
    b->cursor=p; if(!basic_parse_target(b,&target)) return; p=spaces(b->cursor);
    if(!end(p)) { b->error=BASIC_SYNTAX; return; }
    b->cursor=spaces(p);
    if(!b->host.key) { b->error=BASIC_UNSUPPORTED; return; }
    for(;;) {
        for(n=0;n<size;++n) b->host.putc(prompt[n]);
        output(b,"? "); n=overflow=0;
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
                if(n<BASIC_LINE_BYTES-1) { line[n++]=(char)key; b->host.putc((char)key); }
                else overflow=1;
            }
        }
        b->host.putc('\n'); line[n]=0; p=line;
        if(!overflow && integer(&p,&value) && !*p) { basic_value_set(b,&target,value); return; }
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
static const char* skip(const char* p) {
    unsigned char quoted=0;
    while(*p) {
        if(*p=='"') quoted=(unsigned char)!quoted;
        if(*p==':' && !quoted) break;
        ++p;
    }
    return p;
}
static unsigned char data_next(basic* b,basic_source_read read,int* value) {
    const char* p; unsigned int next;
    while(b->data.row<b->used) {
        if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return 0; }
        if(!record(b,read,b->data.row,&next)) return 0;
        if(b->data.column) p=line+b->data.column;
        else p=body(line);
        for(;;) {
            if(b->data_active) {
                if(!integer(&p,value) || (*p && *p!=',' && *p!=':')) { b->error=BASIC_BAD_DATA; return 0; }
                if(*p==',') { b->data.column=(unsigned char)(p-line+1); return 1; }
                b->data_active=0;
                if(*p==':') b->data.column=(unsigned char)(p-line+1);
                else { b->data.row=next; b->data.column=0; }
                return 1;
            }
            p=spaces(p); if(!*p || keyword(&p,"REM")) break;
            if(keyword(&p,"DATA")) { b->data_active=1; b->data.column=(unsigned char)(p-line); continue; }
            p=skip(p); if(!*p) break; ++p;
        }
        b->data.row=next; b->data.column=0;
    }
    b->error=BASIC_OUT_DATA; return 0;
}
static void read_values(basic* b,basic_source_read read) {
    unsigned char count=0,i; int value;
    /* Resolve all destinations once, before consuming DATA or assigning. */
    for(;;) {
        if(count==BASIC_LINE_BYTES/2) { b->error=BASIC_SYNTAX; return; }
        if(!basic_parse_target(b,&targets[count++])) return;
        basic_spaces(b); if(*b->cursor!=',') break; ++b->cursor;
    }
    if(!end(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    b->cursor=spaces(b->cursor);
    for(i=0;i<count;++i) {
        if(!data_next(b,read,&value)) return;
        basic_value_set(b,&targets[i],value); if(b->error) return;
    }
}
static void dimension(basic* b) {
    unsigned char variable,id,fresh,header[2]; unsigned int base,bytes,at,end_offset,n;
    int bound;
    for(;;) {
        basic_spaces(b);
        if(!letter(*b->cursor)) { b->error=BASIC_SYNTAX; return; }
        variable=(unsigned char)(upper(*b->cursor++)-'A'); basic_spaces(b);
        if(*b->cursor!='(') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; bound=basic_expression(b); basic_spaces(b); if(b->error) return;
        if(*b->cursor!=')') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; basic_spaces(b);
        if(!end(b->cursor) && *b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        if(b->arrays[variable]) { b->error=BASIC_REDIM; return; }
        if(bound<0) { b->error=BASIC_SUBSCRIPT; return; }
        if((unsigned int)bound>BASIC_ARRAY_BYTES/2-2) { b->error=BASIC_MEMORY; return; }
        bytes=((unsigned int)bound+2)*2; base=b->array_used;
        if(bytes>BASIC_ARRAY_BYTES-base) { b->error=BASIC_MEMORY; return; }
        fresh=(unsigned char)(b->array_store==BASIC_NO_STORE); id=b->array_store;
        if(fresh && !b->host.create("BASIC-AR",BASIC_ARRAY_BYTES,&id)) { b->error=BASIC_MEMORY; return; }
        end_offset=base+bytes; memset(b->io,0,sizeof b->io);
        for(at=base+2;at<end_offset;at+=n) {
            n=end_offset-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; break; }
            if(!b->host.write(b,id,at,b->io,n)) { b->error=BASIC_IO; break; }
        }
        header[0]=(unsigned char)bound; header[1]=(unsigned char)((unsigned int)bound>>8);
        if(!b->error && !b->host.write(b,id,base,(const char*)header,2)) b->error=BASIC_IO;
        if(b->error) { if(fresh) b->host.release(id); return; }
        b->array_store=id; b->array_used=end_offset; b->arrays[variable]=base+1;
        if(*b->cursor!=',') return; ++b->cursor;
    }
}
static void restore(basic* b,basic_source_read read) {
    const char* p=spaces(b->cursor); unsigned int target=0,row=0,next,n;
    if(!end(p)) {
        if(*p<'0' || *p>'9') { b->error=BASIC_SYNTAX; return; }
        do { n=(unsigned int)(*p++-'0');
            if(target>3276 || (target==3276 && n>7)) { b->error=BASIC_RANGE; return; }
            target=target*10+n;
        } while(*p>='0' && *p<='9');
        if(!target) { b->error=BASIC_RANGE; return; }
    }
    if(!end(p)) { b->error=BASIC_SYNTAX; return; } b->cursor=spaces(p);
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
    if(request==BASIC_REQUEST_INPUT) input(b);
    else if(request==BASIC_REQUEST_READ) read_values(b,read);
    else if(request==BASIC_REQUEST_RESTORE) restore(b,read);
    else if(request==BASIC_REQUEST_DIM) dimension(b);
    else if(request==BASIC_REQUEST_PRINT) print_statement(b);
    else if(request==BASIC_REQUEST_LED) led_statement(b);
    else b->error=BASIC_UNSUPPORTED;
    if(!b->error && !end(b->cursor)) b->error=BASIC_SYNTAX;
}
