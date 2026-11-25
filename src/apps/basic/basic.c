#include "basic.h"
#include <string.h>

static void spaces(basic *b) { while(*b->cursor==' ' || *b->cursor=='\t') ++b->cursor; }
static char upper(char c) { return c>='a' && c<='z'?(char)(c-'a'+'A'):c; }
static unsigned char letter(char c) { c=upper(c); return (unsigned char)(c>='A' && c<='Z'); }
static unsigned char word(basic *b,const char *s)
{
    const char *p; spaces(b); p=b->cursor;
    while(*s && upper(*p)==*s) { ++p; ++s; }
    if(*s || letter(*p) || (*p>='0' && *p<='9') || *p=='$') return 0;
    b->cursor=p; return 1;
}
static void output(basic *b,const char *s) { while(*s) b->host->putc(*s++); }
static void number(basic *b,int n)
{
    char digits[6]; unsigned int u,i=0;
    if(n<0) { b->host->putc('-'); u=(unsigned int)(-(n+1)); ++u; } else u=(unsigned int)n;
    do { digits[i++]=(char)('0'+u%10); u/=10; } while(u);
    while(i) b->host->putc(digits[--i]);
}
static int checked(basic *b,long n)
{
    if(n < -32768L || n > 32767L) { b->error=BASIC_RANGE; return 0; }
    return (int)n;
}
static int expression(basic *b);
static int atom(basic *b)
{
    long n=0; int value=0; char c; unsigned char negative=0;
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
        ++b->cursor;
        if(letter(*b->cursor) || (*b->cursor>='0' && *b->cursor<='9')) b->error=BASIC_SYNTAX;
        value=b->variables[upper(c)-'A'];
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
static int expression(basic *b)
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
static unsigned int line_number(basic *b)
{
    long n=0; spaces(b);
    if(*b->cursor<'0' || *b->cursor>'9') { b->error=BASIC_SYNTAX; return 0; }
    do {
        n=n*10+(*b->cursor++-'0');
        if(n>32767) { b->error=BASIC_RANGE; return 0; }
    } while(*b->cursor>='0' && *b->cursor<='9');
    if(!n) b->error=BASIC_RANGE;
    return (unsigned int)n;
}
static void print(basic *b)
{
    unsigned char newline=1; spaces(b);
    while(*b->cursor && *b->cursor!=':') {
        if(*b->cursor=='"') {
            ++b->cursor;
            while(*b->cursor && *b->cursor!='"') b->host->putc(*b->cursor++);
            if(!*b->cursor) { b->error=BASIC_SYNTAX; return; }
            ++b->cursor;
        } else { int n=expression(b); if(b->error) return; number(b,n); }
        spaces(b); newline=1;
        if(*b->cursor!=',' && *b->cursor!=';') break;
        if(*b->cursor==',') b->host->putc(' ');
        ++b->cursor; spaces(b); newline=0;
    }
    if(newline) b->host->putc('\n');
}
static void statement(basic *b)
{
    int value,index; char variable;
    if(word(b,"REM")) { while(*b->cursor) ++b->cursor; }
    else if(word(b,"PRINT")) print(b);
    else if(word(b,"END") || word(b,"STOP")) b->stopped=1;
    else if(word(b,"GOTO")) b->jump=line_number(b);
    else if(word(b,"IF")) {
        value=expression(b);
        if(!word(b,"THEN")) b->error=BASIC_SYNTAX;
        index=(int)line_number(b); if(value) b->jump=(unsigned int)index;
    } else if(word(b,"LED")) {
        index=expression(b); spaces(b);
        if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; value=expression(b);
        if(index<1 || index>2 || value<0 || value>1) b->error=BASIC_RANGE;
        if(!b->error && (!b->host->led || !b->host->led((unsigned int)index,(unsigned int)value)))
            b->error=BASIC_UNSUPPORTED;
    } else {
        (void)word(b,"LET"); spaces(b); variable=upper(*b->cursor);
        if(!letter(variable)) { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; spaces(b);
        if(*b->cursor!='=') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; value=expression(b);
        if(!b->error) b->variables[variable-'A']=value;
    }
}
static void execute(basic *b)
{
    do {
        if(b->host->cancel && b->host->cancel()) { b->error=BASIC_BREAK; return; }
        statement(b); spaces(b);
        if(b->error) return;
        if(*b->cursor && *b->cursor!=':') { b->error=BASIC_SYNTAX; return; }
        if(b->jump || b->stopped || !*b->cursor) return;
        ++b->cursor;
    } while(*b->cursor);
}
static unsigned int next_line(const char *s,unsigned int pos)
{ while(s[pos] && s[pos]!='\n') ++pos; return s[pos]?(unsigned int)(pos+1):pos; }
static void edit(basic *b,const char *text)
{
    unsigned int n,start=0,end,length,new_length; const char *saved;
    n=line_number(b); spaces(b); if(b->error) return;
    length=(unsigned int)strlen(text);
    if(length>=BASIC_LINE_BYTES) { b->error=BASIC_FULL; return; }
    new_length=*b->cursor?(unsigned int)(length+1):0;
    while(b->program[start]) {
        saved=b->cursor; b->cursor=b->program+start;
        end=line_number(b); b->cursor=saved; if(end>=n) break;
        start=next_line(b->program,start);
    }
    end=start;
    if(b->program[start]) {
        saved=b->cursor; b->cursor=b->program+start;
        if(line_number(b)==n) end=next_line(b->program,start);
        b->cursor=saved;
    }
    if(b->used-(end-start)+new_length>=BASIC_PROGRAM_BYTES) { b->error=BASIC_FULL; return; }
    memmove(b->program+start+new_length,b->program+end,b->used-end+1);
    if(new_length) { memcpy(b->program+start,text,length); b->program[start+length]='\n'; }
    b->used=(unsigned int)(b->used-(end-start)+new_length);
}
static void run(basic *b)
{
    unsigned int pc=0,next,n,length; char source[BASIC_LINE_BYTES];
    memset(b->variables,0,sizeof b->variables);
    while(b->program[pc] && !b->error && !b->stopped) {
        next=next_line(b->program,pc); length=(unsigned int)(next-pc-1);
        memcpy(source,b->program+pc,length); source[length]=0;
        b->cursor=source; b->line=line_number(b); execute(b);
        if(b->jump && !b->error) {
            pc=0;
            while(b->program[pc]) {
                b->cursor=b->program+pc; n=line_number(b);
                if(n==b->jump) break;
                pc=next_line(b->program,pc);
            }
            if(!b->program[pc]) b->error=BASIC_MISSING_LINE;
            b->jump=0;
        } else pc=next;
    }
}
unsigned char basic_load(basic *b,const char *name)
{
    const char *p; unsigned int previous=0,n,length=0,start;
    b->error=0; b->line=0;
    if(!b->host->load || !b->host->load(name,b->scratch,sizeof b->scratch)) return b->error=BASIC_IO;
    b->scratch[BASIC_PROGRAM_BYTES-1]=0;
    p=b->scratch;
    while(*p) {
        b->cursor=p; n=line_number(b); spaces(b); start=(unsigned int)(p-b->scratch);
        if(b->error || n<=previous || !*b->cursor || *b->cursor=='\n') return b->error=BASIC_SYNTAX;
        previous=n;
        while(*p && *p!='\n') ++p;
        length=(unsigned int)(p-b->scratch-start);
        if(length>=BASIC_LINE_BYTES) return b->error=BASIC_FULL;
        if(*p) ++p;
    }
    length=(unsigned int)strlen(b->scratch);
    if(length && b->scratch[length-1]!='\n') {
        if(length+1>=BASIC_PROGRAM_BYTES) return b->error=BASIC_FULL;
        b->scratch[length++]='\n'; b->scratch[length]=0;
    }
    memcpy(b->program,b->scratch,length+1); b->used=length; return BASIC_OK;
}
static void file_command(basic *b,unsigned char saving)
{
    const char *name; char filename[BASIC_LINE_BYTES]; unsigned int length;
    spaces(b); if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    name=++b->cursor;
    while(*b->cursor && *b->cursor!='"') ++b->cursor;
    length=(unsigned int)(b->cursor-name);
    if(*b->cursor!='"' || !length || length>=BASIC_LINE_BYTES) { b->error=BASIC_SYNTAX; return; }
    memcpy(filename,name,length); filename[length]=0;
    ++b->cursor; spaces(b); if(*b->cursor) { b->error=BASIC_SYNTAX; return; }
    if(saving) {
        if(!b->host->save) b->error=BASIC_UNSUPPORTED;
        else if(!b->host->save(filename,b->program,b->used)) b->error=BASIC_IO;
    } else (void)basic_load(b,filename);
}
void basic_init(basic *b,const basic_host *host) { memset(b,0,sizeof *b); b->host=host; }
unsigned char basic_submit(basic *b,const char *text)
{
    b->error=b->depth=b->stopped=0; b->line=b->jump=0; b->cursor=text; spaces(b);
    if(*b->cursor>='0' && *b->cursor<='9') edit(b,b->cursor);
    else if(word(b,"LOAD")) file_command(b,0);
    else if(word(b,"SAVE")) file_command(b,1);
    else if(word(b,"RUN")) { spaces(b); if(*b->cursor) b->error=BASIC_SYNTAX; else run(b); }
    else if(word(b,"LIST")) { spaces(b); if(*b->cursor) b->error=BASIC_SYNTAX; else output(b,b->program); }
    else if(word(b,"NEW")) { spaces(b); if(*b->cursor) b->error=BASIC_SYNTAX; else { b->used=0; b->program[0]=0; } }
    else if(*b->cursor) { execute(b); if(!b->error && b->jump) b->error=BASIC_UNSUPPORTED; }
    return b->error;
}
void basic_report(basic *b)
{
    static const char * const messages[]={"OK","Syntax error","Range/depth error","Program full",
        "Division by zero","Missing line","Break","File error","Unsupported"};
    if(b->error) { output(b,"? "); output(b,messages[b->error]); if(b->line) { output(b," in "); number(b,(int)b->line); } b->host->putc('\n'); }
}
