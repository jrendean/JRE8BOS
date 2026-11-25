#include "basic.h"
#include <string.h>

static void spaces(basic *b) { while(*b->cursor==' ' || *b->cursor=='\t') ++b->cursor; }
static char upper(char c) { return c>='a' && c<='z'?(char)(c-'a'+'A'):c; }
static unsigned char letter(char c) { c=upper(c); return (unsigned char)(c>='A' && c<='Z'); }
static void reset_data(basic* b) { b->data.row=0; b->data.column=b->data_active=0; }
static void skip_statement(basic* b) {
    unsigned char quoted=0;
    while(*b->cursor) {
        if(*b->cursor=='"') quoted=(unsigned char)!quoted;
        if(*b->cursor==':' && !quoted) break;
        ++b->cursor;
    }
}
static unsigned char word(basic *b,const char *s)
{
    const char *p; spaces(b); p=b->cursor;
    while(*s && upper(*p)==*s) { ++p; ++s; }
    if(*s || letter(*p) || (*p>='0' && *p<='9') || *p=='$') return 0;
    b->cursor=p; return 1;
}
static void output(basic *b,const char *s) { while(*s) b->host.putc(*s++); }
static void number(basic *b,int n)
{
    char digits[6]; unsigned int u,i=0;
    if(n<0) { b->host.putc('-'); u=(unsigned int)(-(n+1)); ++u; } else u=(unsigned int)n;
    do { digits[i++]=(char)('0'+u%10); u/=10; } while(u);
    while(i) b->host.putc(digits[--i]);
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
            while(*b->cursor && *b->cursor!='"') b->host.putc(*b->cursor++);
            if(!*b->cursor) { b->error=BASIC_SYNTAX; return; }
            ++b->cursor;
        } else { int n=expression(b); if(b->error) return; number(b,n); }
        spaces(b); newline=1;
        if(*b->cursor!=',' && *b->cursor!=';') break;
        if(*b->cursor==',') b->host.putc(' ');
        ++b->cursor; spaces(b); newline=0;
    }
    if(newline) b->host.putc('\n');
}
static unsigned char statement_end(basic* b) {
    spaces(b);
    if(*b->cursor && *b->cursor!=':') { b->error=BASIC_SYNTAX; return 0; }
    return (unsigned char)!b->error;
}
static void after_statement(basic* b,basic_position* position) {
    position->row=*b->cursor?b->pc.row:b->next_row;
    position->column=*b->cursor?(unsigned char)(b->cursor-b->text+1):0;
}
static void skip_loop(basic*,unsigned char);
static void for_statement(basic* b) {
    int start,limit,step=1; unsigned char variable,i; basic_for_frame* frame;
    spaces(b); variable=(unsigned char)(upper(*b->cursor)-'A');
    if(variable>=26) { b->error=BASIC_SYNTAX; return; }
    ++b->cursor; spaces(b);
    if(*b->cursor!='=') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor; start=expression(b);
    if(b->error) return;
    if(!word(b,"TO")) { b->error=BASIC_SYNTAX; return; }
    limit=expression(b); if(b->error) return;
    if(word(b,"STEP")) step=expression(b);
    if(!statement_end(b)) return;
    if(!step) { b->error=BASIC_RANGE; return; }
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    for(i=0;i<b->for_count;++i) if(b->loops[i].variable==variable) { b->error=BASIC_LOOP; return; }
    if(b->for_count==BASIC_FOR_DEPTH) { b->error=BASIC_STACK; return; }
    b->variables[variable]=start;
    if(step>0?start>limit:start<limit) { skip_loop(b,variable); return; }
    frame=&b->loops[b->for_count++];
    after_statement(b,&frame->resume);
    frame->variable=variable; frame->limit=limit; frame->step=step; frame->call_depth=b->call_count;
}
static void next_statement(basic* b) {
    unsigned char variable=255; int value; basic_for_frame* frame;
    spaces(b);
    if(letter(*b->cursor)) { variable=(unsigned char)(upper(*b->cursor)-'A'); ++b->cursor; }
    if(!statement_end(b)) return;
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    if(!b->for_count) { b->error=BASIC_LOOP; return; }
    frame=&b->loops[b->for_count-1];
    if(frame->call_depth!=b->call_count || (variable!=255 && variable!=frame->variable)) {
        b->error=BASIC_LOOP; return;
    }
    value=checked(b,(long)b->variables[frame->variable]+frame->step);
    if(b->error) return;
    b->variables[frame->variable]=value;
    if(frame->step>0?value<=frame->limit:value>=frame->limit) {
        b->pc=frame->resume; b->flow=1;
    } else --b->for_count;
}
static void gosub_statement(basic* b) {
    unsigned int target=line_number(b); basic_call_frame* frame;
    if(!statement_end(b)) return;
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    if(b->call_count==BASIC_CALL_DEPTH) { b->error=BASIC_STACK; return; }
    frame=&b->calls[b->call_count++]; after_statement(b,&frame->resume);
    frame->for_depth=b->for_count; b->jump=target;
}
static void return_statement(basic* b) {
    basic_call_frame* frame;
    if(!statement_end(b)) return;
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    if(!b->call_count) { b->error=BASIC_RETURN; return; }
    frame=&b->calls[--b->call_count];
    b->for_count=frame->for_depth; b->pc=frame->resume; b->flow=1;
}
static void statement(basic *b)
{
    int value,index; char variable;
    if(word(b,"REM")) { while(*b->cursor) ++b->cursor; }
    else if(word(b,"PRINT")) print(b);
    else if(word(b,"END") || word(b,"STOP")) b->stopped=1;
    else if(word(b,"GOTO")) b->jump=line_number(b);
    else if(word(b,"GOSUB")) gosub_statement(b);
    else if(word(b,"RETURN")) return_statement(b);
    else if(word(b,"FOR")) for_statement(b);
    else if(word(b,"NEXT")) next_statement(b);
    else if(word(b,"INPUT")) b->request=BASIC_REQUEST_INPUT;
    else if(word(b,"READ")) b->request=BASIC_REQUEST_READ;
    else if(word(b,"RESTORE")) b->request=BASIC_REQUEST_RESTORE;
    else if(word(b,"DATA")) skip_statement(b);
    else if(word(b,"IF")) {
        value=expression(b);
        if(!word(b,"THEN")) b->error=BASIC_SYNTAX;
        index=(int)line_number(b); if(value) b->jump=(unsigned int)index;
    } else if(word(b,"LED")) {
        index=expression(b); spaces(b);
        if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; value=expression(b);
        if(index<1 || index>2 || value<0 || value>1) b->error=BASIC_RANGE;
        if(!b->error && (!b->host.led || !b->host.led((unsigned int)index,(unsigned int)value)))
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
        spaces(b); if(!*b->cursor) return;
        if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return; }
        statement(b); spaces(b);
        if(b->error || b->request) return;
        if(*b->cursor && *b->cursor!=':') { b->error=BASIC_SYNTAX; return; }
        if(b->jump || b->flow || b->stopped || !*b->cursor) return;
        ++b->cursor;
    } while(*b->cursor);
}
/* All program offsets are logical bytes. No pointers into banked RAM escape. */
static unsigned char read_bytes(basic* b,unsigned char store,unsigned int at,char* data,unsigned int n) {
    if(!b->host.read(b,store,at,data,n)) { b->error=BASIC_IO; return 0; }
    return 1;
}
static unsigned char write_bytes(basic* b,unsigned char store,unsigned int at,const char* data,unsigned int n) {
    if(!b->host.write(b,store,at,data,n)) { b->error=BASIC_IO; return 0; }
    return 1;
}
static unsigned char get_line(basic* b,unsigned char store,unsigned int used,unsigned int at,unsigned int* next) {
    unsigned int n=used-at,i;
    if(n>BASIC_LINE_BYTES) n=BASIC_LINE_BYTES;
    if(!read_bytes(b,store,at,b->text,n)) return 0;
    for(i=0;i<n;++i) if(b->text[i]=='\n') { b->text[i]=0; *next=at+i+1; return 1; }
    /* A file may omit its final newline. Leave room for the terminator. */
    if(n<BASIC_LINE_BYTES && at+n==used) { b->text[n]=0; *next=used; return 1; }
    b->error=BASIC_FULL; return 0;
}
static unsigned char copy_bytes(basic* b,unsigned int from,unsigned int to,unsigned int n) {
    unsigned int chunk;
    while(n) {
        chunk=n>BASIC_IO_BYTES?BASIC_IO_BYTES:n;
        if(!read_bytes(b,b->active,from,b->io,chunk) || !write_bytes(b,b->spare,to,b->io,chunk)) return 0;
        from+=chunk; to+=chunk; n-=chunk;
    }
    return 1;
}
static void swap_store(basic* b,unsigned int used) {
    unsigned char old=b->active; b->active=b->spare; b->spare=old; b->used=used;
    reset_data(b);
}
static void edit(basic* b,const char* text) {
    unsigned int target,start=0,end,next,n,length,new_length,total;
    char newline='\n';
    target=line_number(b); spaces(b); if(b->error) return;
    length=(unsigned int)strlen(text);
    if(length>=BASIC_LINE_BYTES) { b->error=BASIC_FULL; return; }
    new_length=*b->cursor?length+1:0;
    end=0;
    while(start<b->used) {
        if(!get_line(b,b->active,b->used,start,&next)) return;
        b->cursor=b->text; n=line_number(b);
        if(n>=target) { end=n==target?next:start; break; }
        start=next; end=start;
    }
    total=b->used-(end-start)+new_length;
    if(total>=BASIC_PROGRAM_BYTES) { b->error=BASIC_FULL; return; }
    if(!copy_bytes(b,0,0,start)) return;
    if(new_length && (!write_bytes(b,b->spare,start,text,length) ||
       !write_bytes(b,b->spare,start+length,&newline,1))) return;
    if(!copy_bytes(b,end,start+new_length,b->used-end)) return;
    swap_store(b,total);
}
static void list(basic* b) {
    unsigned int at=0,n,i;
    while(at<b->used) {
        n=b->used-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
        if(!read_bytes(b,b->active,at,b->io,n)) return;
        for(i=0;i<n;++i) b->host.putc(b->io[i]);
        at+=n;
    }
}
/* A zero-trip FOR skips physical statements, respecting strings and REM.
 * No statements in the skipped body are executed or expression-evaluated. */
static void skip_loop(basic* b,unsigned char variable) {
    unsigned int nesting=1; unsigned char quoted;
    after_statement(b,&b->pc);
    while(b->pc.row<b->used) {
        if(!get_line(b,b->active,b->used,b->pc.row,&b->next_row)) return;
        b->cursor=b->text;
        if(b->pc.column) b->cursor+=b->pc.column;
        else (void)line_number(b);
        if(b->error) return;
        for(;;) {
            spaces(b); if(!*b->cursor) break;
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return; }
            if(word(b,"REM")) break;
            if(word(b,"FOR")) ++nesting;
            else if(word(b,"NEXT") && --nesting==0) {
                spaces(b);
                if(letter(*b->cursor)) {
                    if(upper(*b->cursor)!=(char)('A'+variable)) { b->error=BASIC_LOOP; return; }
                    ++b->cursor;
                }
                if(!statement_end(b)) return;
                after_statement(b,&b->pc); b->flow=1; return;
            }
            quoted=0;
            while(*b->cursor) {
                if(*b->cursor=='"') quoted=(unsigned char)!quoted;
                if(*b->cursor==':' && !quoted) break;
                ++b->cursor;
            }
            if(!*b->cursor) break;
            ++b->cursor;
        }
        b->pc.row=b->next_row; b->pc.column=0;
    }
    b->error=BASIC_LOOP;
}
static void run_loop(basic* b,unsigned char continuing) {
    unsigned int next,n;
    while(b->pc.row<b->used && !b->error && !b->stopped) {
        if(continuing) { if(*b->cursor==':') ++b->cursor; continuing=0; }
        else {
            if(!get_line(b,b->active,b->used,b->pc.row,&b->next_row)) break;
            b->cursor=b->text; b->line=line_number(b);
            if(b->pc.column) b->cursor=b->text+b->pc.column;
        }
        execute(b);
        if(b->request && !b->error) return;
        if(b->jump && !b->error) {
            b->pc.row=0; b->pc.column=0;
            while(b->pc.row<b->used) {
                if(!get_line(b,b->active,b->used,b->pc.row,&next)) break;
                b->cursor=b->text; n=line_number(b);
                if(n==b->jump) break;
                b->pc.row=next;
            }
            if(b->pc.row==b->used) b->error=BASIC_MISSING_LINE;
            b->jump=0;
        } else if(b->flow) b->flow=0;
        else { b->pc.row=b->next_row; b->pc.column=0; }
    }
    b->running=b->flow=b->for_count=b->call_count=0;
}
static void run(basic* b) {
    memset(b->variables,0,sizeof b->variables); reset_data(b);
    b->pc.row=0; b->pc.column=0; b->running=1;
    b->for_count=b->call_count=0; run_loop(b,0);
}
unsigned char basic_load(basic* b,const char* name) {
    unsigned int at=0,next,used=0,previous=0,n;
    char newline='\n',last;
    b->error=0; b->line=0;
    if(!b->host.load || !b->host.load(b,name,b->spare,&used)) return b->error=BASIC_IO;
    if(used>=BASIC_PROGRAM_BYTES) return b->error=BASIC_FULL;
    while(at<used) {
        if(!get_line(b,b->spare,used,at,&next)) return b->error;
        b->cursor=b->text; n=line_number(b); spaces(b);
        if(b->error || n<=previous || !*b->cursor) return b->error=BASIC_SYNTAX;
        previous=n; at=next;
    }
    if(used) {
        if(!read_bytes(b,b->spare,used-1,&last,1)) return b->error;
        if(last!='\n') {
            if(used+1>=BASIC_PROGRAM_BYTES) return b->error=BASIC_FULL;
            if(!write_bytes(b,b->spare,used++,&newline,1)) return b->error;
        }
    }
    swap_store(b,used); return BASIC_OK;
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
        if(!b->host.save) b->error=BASIC_UNSUPPORTED;
        else if(!b->host.save(filename,b->active,b->used)) b->error=BASIC_IO;
    } else (void)basic_load(b,filename);
}
void basic_destroy(basic* b) {
    if(b->active!=BASIC_NO_STORE) b->host.release(b->active);
    if(b->spare!=BASIC_NO_STORE) b->host.release(b->spare);
    b->active=b->spare=BASIC_NO_STORE;
}
void basic_init(basic* b,const basic_host* host) {
    unsigned char id;
    memset(b,0,sizeof *b); b->host=*host; b->active=b->spare=BASIC_NO_STORE;
    if(!b->host.create("BASIC-A",BASIC_PROGRAM_BYTES,&id)) { b->error=BASIC_FULL; return; }
    b->active=id;
    if(!b->host.create("BASIC-B",BASIC_PROGRAM_BYTES,&id)) { basic_destroy(b); b->error=BASIC_FULL; return; }
    b->spare=id;
}
unsigned char basic_submit(basic *b,const char *text)
{
    b->error=b->depth=b->stopped=b->request=0; b->line=b->jump=0; b->cursor=text; spaces(b);
    if(*b->cursor>='0' && *b->cursor<='9') edit(b,b->cursor);
    else if(word(b,"LOAD")) file_command(b,0);
    else if(word(b,"SAVE")) file_command(b,1);
    else if(word(b,"RUN")) { spaces(b); if(*b->cursor) b->error=BASIC_SYNTAX; else run(b); }
    else if(word(b,"LIST")) { spaces(b); if(*b->cursor) b->error=BASIC_SYNTAX; else list(b); }
    else if(word(b,"NEW")) { spaces(b); if(*b->cursor) b->error=BASIC_SYNTAX; else { b->used=0; reset_data(b); } }
    else if(*b->cursor) { execute(b); if(!b->error && b->jump) b->error=BASIC_UNSUPPORTED; }
    return b->error;
}
unsigned char basic_resume(basic* b) {
    if(b->running) run_loop(b,1);
    else if(!b->error) {
        if(*b->cursor==':') ++b->cursor;
        execute(b);
        if(!b->error && b->jump) b->error=BASIC_UNSUPPORTED;
    }
    return b->error;
}
void basic_report(basic *b)
{
    static const char * const messages[]={"OK","Syntax error","Range/depth error","Program full",
        "Division by zero","Missing line","Break","File error","Unsupported",
        "FOR/NEXT error","RETURN without GOSUB","Control stack full","Out of DATA","Bad DATA"};
    if(b->error) { output(b,"? "); output(b,messages[b->error]); if(b->line) { output(b," in "); number(b,(int)b->line); } b->host.putc('\n'); }
}
