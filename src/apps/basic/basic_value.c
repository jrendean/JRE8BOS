#define BASIC_VALUE_ALIASES
#include "basic_value.h"
#include <string.h>
void spaces(basic *b) { while(*b->cursor==' ' || *b->cursor=='\t') ++b->cursor; }
char upper(char c) { return c>='a' && c<='z'?(char)(c-'a'+'A'):c; }
unsigned char letter(char c) { c=upper(c); return (unsigned char)(c>='A' && c<='Z'); }
unsigned char word(basic *b,const char *s)
{
    const char *p; spaces(b); p=b->cursor;
    while(*s && upper(*p)==*s) { ++p; ++s; }
    if(*s || letter(*p) || (*p>='0' && *p<='9') || *p=='$') return 0;
    b->cursor=p; return 1;
}
int checked(basic *b,long n)
{
    if(n < -32768L || n > 32767L) { b->error=BASIC_RANGE; return 0; }
    return (int)n;
}
int expression(basic *b);
void basic_arrays_clear(basic* b) {
    if(b->array_store!=BASIC_NO_STORE) b->host.release(b->array_store);
    b->array_store=BASIC_NO_STORE; b->array_used=0;
    memset(b->arrays,0,sizeof b->arrays);
}
unsigned char basic_parse_target(basic* b,basic_target* target) {
    unsigned char bytes[2]; unsigned int base,limit; int index;
    spaces(b);
    if(!letter(*b->cursor)) { b->error=BASIC_SYNTAX; return 0; }
    target->variable=(unsigned char)(upper(*b->cursor++)-'A');
    if(letter(*b->cursor) || (*b->cursor>='0' && *b->cursor<='9') || *b->cursor=='$') {
        b->error=BASIC_SYNTAX; return 0;
    }
    spaces(b); target->offset=BASIC_SCALAR_OFFSET;
    if(*b->cursor!='(') return 1;
    ++b->cursor; index=expression(b); spaces(b);
    if(b->error) return 0;
    if(*b->cursor!=')') { b->error=BASIC_SYNTAX; return 0; } ++b->cursor;
    if(!b->arrays[target->variable] || b->array_store==BASIC_NO_STORE) { b->error=BASIC_ARRAY; return 0; }
    if(index<0) { b->error=BASIC_SUBSCRIPT; return 0; }
    base=b->arrays[target->variable]-1;
    if(!b->host.read(b,b->array_store,base,(char*)bytes,2)) { b->error=BASIC_IO; return 0; }
    limit=(unsigned int)bytes[0]|((unsigned int)bytes[1]<<8);
    if(base>BASIC_ARRAY_BYTES-2 || limit>BASIC_ARRAY_BYTES/2-2 ||
       limit+1>(BASIC_ARRAY_BYTES-base-2)/2) { b->error=BASIC_IO; return 0; }
    if((unsigned int)index>limit) { b->error=BASIC_SUBSCRIPT; return 0; }
    target->offset=base+2+(unsigned int)index*2; return 1;
}
int basic_value_get(basic* b,const basic_target* target) {
    unsigned char bytes[2]; unsigned int value;
    if(target->offset==BASIC_SCALAR_OFFSET) return b->variables[target->variable];
    if(!b->host.read(b,b->array_store,target->offset,(char*)bytes,2)) { b->error=BASIC_IO; return 0; }
    value=(unsigned int)bytes[0]|((unsigned int)bytes[1]<<8);
    if(bytes[1]&128) return (int)(value&0x7FFFU)+(-32767-1);
    return (int)value;
}
void basic_value_set(basic* b,const basic_target* target,int value) {
    unsigned char bytes[2]; unsigned int encoded=(unsigned int)value;
    if(target->offset==BASIC_SCALAR_OFFSET) { b->variables[target->variable]=value; return; }
    bytes[0]=(unsigned char)encoded; bytes[1]=(unsigned char)(encoded>>8);
    if(!b->host.write(b,b->array_store,target->offset,(const char*)bytes,2)) b->error=BASIC_IO;
}
static int atom(basic *b)
{
    long n=0; int value=0; char c; unsigned char negative=0; basic_target target;
    spaces(b);
    if(b->depth>=BASIC_DEPTH) { b->error=BASIC_RANGE; return 0; }
    ++b->depth; c=*b->cursor;
    if(c=='+' || c=='-') { negative=(unsigned char)(c=='-'); ++b->cursor; spaces(b); }
    c=*b->cursor;
    if(c>='0' && c<='9') {
        do {
            n=n*10+(*b->cursor++-'0');
            if(n>32768L) { b->error=BASIC_RANGE; break; }
        } while(*b->cursor>='0' && *b->cursor<='9');
        value=checked(b,negative?-n:n); negative=0;
    } else if(letter(c)) {
        if(basic_parse_target(b,&target)) value=basic_value_get(b,&target);
    } else if(c=='(') {
        ++b->cursor; value=expression(b); spaces(b);
        if(!b->error) { if(*b->cursor!=')') b->error=BASIC_SYNTAX; else ++b->cursor; }
    } else b->error=BASIC_SYNTAX;
    --b->depth; return negative?checked(b,-(long)value):value;
}
static int product(basic *b)
{
    int a=atom(b),v; char op;
    for(;;) {
        spaces(b); op=*b->cursor;
        if(b->error || (op!='*' && op!='/')) return a;
        ++b->cursor; v=atom(b);
        if(b->error) return 0;
        if(op=='/' && !v) { b->error=BASIC_DIVZERO; return 0; }
        if(op=='*') a=checked(b,(long)a*v);
        else if(a==-32768L && v==-1) { b->error=BASIC_RANGE; return 0; }
        else a=a/v;
    }
}
static int sum(basic *b)
{
    int a=product(b),v; char op;
    for(;;) {
        spaces(b); op=*b->cursor;
        if(b->error || (op!='+' && op!='-')) return a;
        ++b->cursor; v=product(b);
        if(!b->error) a=checked(b,op=='+'?(long)a+v:(long)a-v);
    }
}
int expression(basic *b)
{
    int a=sum(b),v; char op,second=0;
    spaces(b); op=*b->cursor;
    if(b->error || (op!='=' && op!='<' && op!='>')) return a;
    ++b->cursor;
    if(*b->cursor=='=' || (op=='<' && *b->cursor=='>')) second=*b->cursor++;
    v=sum(b);
    if(op=='=') return a==v?-1:0;
    if(op=='<') return (second=='='?a<=v:second=='>'?a!=v:a<v)?-1:0;
    return (second=='='?a>=v:a>v)?-1:0;
}
