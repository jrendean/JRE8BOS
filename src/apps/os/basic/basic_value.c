#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
#define BASIC_VALUE_ALIASES
#include "basic_value.h"
#include "basic_string.h"
#include <string.h>
void BASIC_VALUE_CALL spaces(register basic *b) BASIC_VALUE_CALL_END {
    register const char* p=b->cursor;
    while(*p==' ' || *p=='\t') ++p;
    b->cursor=p;
}
#ifndef BASIC_MATH_MODULE
/* Use the same ASCII conversion in token matching and filename normalization. */
/* Pass stable byte expressions: this macro may evaluate its argument again. */
#define ASCII_UPPER(c) ((unsigned char)((c)-'a')<26?(char)((c)&0xDF):(c))
char BASIC_VALUE_CALL upper(char c) BASIC_VALUE_CALL_END { return ASCII_UPPER(c); }
unsigned char BASIC_VALUE_CALL letter(char c) BASIC_VALUE_CALL_END { return (unsigned char)((c&0xDF)-'A')<26; }
const char* basic_token(register const char* p,register const char* text) {
    while(*text) {
        if(upper(*p)!=*text) return 0;
        ++p; ++text;
    }
    if(letter(*p) || (unsigned char)(*p-'0')<10 || *p=='$') return 0;
    return p;
}
unsigned char BASIC_VALUE_CALL basic_boundary(const char* p) BASIC_VALUE_CALL_END {
    while(*p==' ' || *p=='\t') ++p;
    return (unsigned char)(!*p || *p==':' || basic_token(p,"ELSE"));
}
unsigned char word(register basic *b,const char *s)
{
    const char* end; spaces(b); end=basic_token(b->cursor,s);
    if(!end) return 0;
    b->cursor=end; return 1;
}
#endif
#if !defined(JRE8BOS_APP) || defined(BASIC_ENGINE)
int checked(register basic* b,long n) {
    if(n < -32768L || n > 32767L) { b->error=BASIC_RANGE; return 0; }
    return (int)n;
}
#endif
int basic_compare(int order,char op,char second) {
    if(!order) return (op=='=' || second=='=')?-1:0;
    return (order<0?op=='<':(op=='>' || second=='>'))?-1:0;
}
#ifndef BASIC_MATH_MODULE
int expression(register basic *b);
#ifdef BASIC_ENGINE
unsigned char basic_input_kind(register basic* b) {
    return word(b,"STICK")?5:word(b,"STRIG")?6:word(b,"MOUSE")?7:word(b,"RND")?8:0;
}
#endif
#if !defined(BASIC_ENGINE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
unsigned char basic_numeric_function(const char** cursor) {
    static const char names[]="LEN\0ASC\0VAL\0DEVICE\0STICK\0STRIG\0MOUSE\0EOF\0"
        "ABS\0SGN\0RND\0INT\0FIX\0CSNG\0CINT\0";
    const char *name=names,*p; unsigned char kind=1;
    while(*name) {
        p=basic_token(*cursor,name);
        if(p) {
            *cursor=p; return kind;
        }
        while(*name++) {} ++kind;
    }
    return 0;
}
#endif
#if !defined(BASIC_STRING_MODULE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
void basic_arrays_clear(register basic* b) {
#ifdef JRE8BOS_APP
    basic_channels_reset(b);
#endif
    if(b->string_store!=BASIC_NO_STORE) b->host.release(b->string_store);
    b->string_store=BASIC_NO_STORE;
    /* The guest borrows the tail of the source service object. */
#ifndef JRE8BOS_APP
    if(b->array_store!=BASIC_NO_STORE) b->host.release(b->array_store);
#endif
    b->array_store=BASIC_NO_STORE; b->array_used=0;
    memset(b->arrays,0,sizeof b->arrays);
}
#endif
unsigned char basic_parse_target(register basic* b,register basic_target* target) {
    register const char* p; unsigned int base,limit,index;
    spaces(b);
    p=b->cursor;
    target->variable=(unsigned char)((*p++&0xdf)-'A');
    if(target->variable>=26) goto syntax;
    b->cursor=p;
    if(*p=='$') { b->error=BASIC_TYPE; return 0; }
    if(letter(*p) || (unsigned char)(*p-'0')<10) goto syntax;
    spaces(b); target->offset=BASIC_SCALAR_OFFSET;
    if(*b->cursor!='(') return 1;
    ++b->cursor; index=(unsigned int)expression(b); spaces(b);
    if(b->error) return 0;
    if(!b->arrays[target->variable]) { b->error=BASIC_ARRAY; return 0; }
    base=b->arrays[target->variable]-1;
    /* Both guest CPUs store 16-bit values little endian. */
#ifdef JRE8BOS_APP
    if(!b->host.read(b,b->array_store,base,(char*)&limit,2)) { b->error=BASIC_IO; return 0; }
#else
    target->offset=base;
    limit=(unsigned int)basic_value_get(b,target);
    if(b->error) return 0;
#endif
    if(limit&0x8000U) {
        /* Matrix header holds inclusive bounds. Check both coordinates before
         * flattening so a bad column cannot address the following row. */
        unsigned int column,width=(limit&255)+1;
        limit=(limit&0x7fffU)>>8;
        if(*b->cursor!=',') { b->error=BASIC_SUBSCRIPT; return 0; }
        ++b->cursor; column=(unsigned int)expression(b); spaces(b);
        if(b->error) return 0;
        if(index>limit || column>=width) { b->error=BASIC_SUBSCRIPT; return 0; }
        limit=(limit+1)*width-1;
        index=index*width+column;
    }
    if(*b->cursor!=')') goto syntax;
    ++b->cursor;
    /* Validate against initialized storage in either layout. A record needs
     * a bound and at least one cell. Subtract only after ordering the ends. */
    if(index>limit) { b->error=BASIC_SUBSCRIPT; return 0; }
#ifdef JRE8BOS_APP
    /* DIM verifies capacity before publishing a record. Validate the selected
     * cell as well, including a damaged header that describes too many cells. */
    {
        unsigned char shift=BASIC_CELL_SHIFT(b,target->variable);
        if(base>=b->array_used || b->array_used-base<2 ||
           limit>=((b->array_used-base-2)>>shift)) { b->error=BASIC_IO; return 0; }
        target->offset=base+2+(index<<shift);
    }
#else
    if(base>=b->array_used || limit>BASIC_ARRAY_BYTES/2-2 ||
       (limit+2)*2>b->array_used-base) { b->error=BASIC_IO; return 0; }
    target->offset=base+2+index*2;
#endif
    return 1;
syntax:
    b->error=BASIC_SYNTAX; return 0;
}
static int decode(const char* bytes) {
    /* Sign-extend explicitly, including on wider host ints. */
    return (int)(signed char)bytes[1]*256+(unsigned char)bytes[0];
}
basic_number basic_value_get(register basic* b,register const basic_target* target) {
#ifdef JRE8BOS_APP
    union { basic_single real; int integer; } cell;
    unsigned char packed;
    if(target->offset==BASIC_SCALAR_OFFSET) return b->host.math->scalars[target->variable];
    packed=b->host.math->integer_name[target->variable];
    if(!b->host.read(b,b->array_store,target->offset,(char*)&cell,packed?2:4)) {
        b->error=BASIC_IO; return 0;
    }
    if(packed) return b->host.math->number(cell.integer);
    return cell.real;
#else
    char bytes[2];
    if(target->offset==BASIC_SCALAR_OFFSET) return b->variables[target->variable];
    if(!b->host.read(b,b->array_store,target->offset,bytes,2)) { b->error=BASIC_IO; return 0; }
    return decode(bytes);
#endif
}
#if !defined(BASIC_STRING_MODULE) && !defined(BASIC_DEVICE_MODULE) && !defined(BASIC_MEMORY_MODULE)
void basic_value_set(register basic* b,const basic_target* target,basic_number value) {
#ifdef JRE8BOS_APP
    int cell;
    if(b->host.math->integer_name[target->variable]) {
        unsigned char error=b->host.math->integer(value,&cell);
        if(error) { b->error=error; return; }
        value=b->host.math->number(cell);
    }
    if(target->offset==BASIC_SCALAR_OFFSET) { b->host.math->scalars[target->variable]=value; return; }
    if(!b->host.math->integer_name[target->variable]) {
        if(!b->host.write(b,b->array_store,target->offset,(const char*)&value,4)) b->error=BASIC_IO;
        return;
    }
    if(!b->host.write(b,b->array_store,target->offset,(const char*)&cell,2)) b->error=BASIC_IO;
#else
    unsigned char bytes[2]; unsigned int encoded=(unsigned int)value;
    if(target->offset==BASIC_SCALAR_OFFSET) { b->variables[target->variable]=value; return; }
    bytes[0]=(unsigned char)encoded; bytes[1]=(unsigned char)(encoded>>8);
    if(!b->host.write(b,b->array_store,target->offset,(const char*)bytes,2)) b->error=BASIC_IO;
#endif
}
#endif
/* Allocate a reference descriptor only on the reference path, rather than in
 * every recursive numeric/string atom's stack frame. The cc65 build keeps
 * the inline form: its string overlay cannot afford the extra helper code. */
#if defined(_Z80) && !defined(JRE8BOS_APP)
static int reference(register basic* b) {
    basic_target target;
    return basic_parse_target(b,&target)?basic_value_get(b,&target):0;
}
#endif
/* Decimal magnitudes for signed literals and line numbers. The caller
 * validates the first digit. Publish the cursor once after scanning, including
 * on overflow. Only the literal -32768 may use the extra magnitude. */
unsigned int BASIC_VALUE_CALL basic_decimal(basic* b) BASIC_VALUE_CALL_END {
    register const char* p=b->cursor;
    unsigned int n=0;
    unsigned char d;
    do {
        d=(unsigned char)(*p++-'0');
        if(n>3276U || (n==3276U && d>8)) { b->error=BASIC_RANGE; break; }
        n=n*10+d;
    } while((unsigned char)(*p-'0')<10);
    b->cursor=p;
    return n;
}

#ifdef JRE8BOS_APP
static basic_single atom(register basic *b)
#else
static int atom(register basic *b)
#endif
{
    int value=0; char c; unsigned char negative=0;
#ifdef JRE8BOS_APP
    basic_single real=0;
#endif
#if !defined(_Z80) || defined(JRE8BOS_APP)
    basic_target target;
#endif
#if !defined(BASIC_ENGINE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
    unsigned char function;
#endif
#ifdef BASIC_ENGINE
    unsigned char function; unsigned int index;
#endif
    spaces(b);
    if(b->depth>=BASIC_DEPTH) { b->error=BASIC_RANGE; return 0; }
    ++b->depth;
#if !defined(BASIC_ENGINE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
    if(b->depth>b->eval_peak) b->eval_peak=b->depth;
#endif
    c=*b->cursor;
    if(c=='+' || c=='-') { negative=(unsigned char)(c=='-'); ++b->cursor; spaces(b); }
    c=*b->cursor;
#ifdef BASIC_ENGINE
    /* A device keyword needs at least two letters. Avoid three keyword probes
     * for literals and single-letter variables. Guard NUL before looking ahead;
     * the shared matcher still owns case and full token-boundary validation. */
    function=c && letter(b->cursor[1])?basic_input_kind(b):0;
#ifdef JRE8BOS_APP
    if(function==8) real=b->host.math->random(b,0);
    else
#endif
    if(function) {
        spaces(b);
        if(*b->cursor!='(') b->error=BASIC_SYNTAX;
        else {
            ++b->cursor; value=expression(b); spaces(b);
            if(*b->cursor!=')') b->error=BASIC_SYNTAX; else ++b->cursor;
            index=(unsigned int)value;
            if(function!=7) --index;
            if(!b->error && index>(function==7?4u:3u)) b->error=BASIC_RANGE;
            if(!b->error) value=b->host.device((unsigned char)(index+4*(function-5)));
        }
    } else
#endif
#if defined(JRE8BOS_APP) && (defined(BASIC_IO_MODULE) || defined(BASIC_MEMORY_MODULE))
    if((c=='R' || c=='r') && word(b,"RND")) real=b->host.math->random(b,0);
    else
#endif
#if !defined(BASIC_ENGINE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
    if(basic_string_start(b->cursor) && (c!='(' || basic_string_value(b)==2)) value=basic_string_compare(b);
    else if((function=basic_numeric_function(&b->cursor))!=0) {
#ifdef JRE8BOS_APP
        if(function==11) real=basic_string_random(b);
        else real=basic_string_number(b,function);
#else
        value=basic_string_number(b,function);
#endif
    }
    else
#endif
    if((unsigned char)c==BASIC_INLINE_NUMBER || (unsigned char)c==BASIC_INLINE_SINGLE) {
        const unsigned char allowed=(unsigned char)b->cursor[BASIC_INLINE_SIZE(b->cursor)-1];
        if(b->depth>allowed) b->error=BASIC_RANGE;
#if !defined(BASIC_ENGINE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
        c=(char)(b->depth+BASIC_DEPTH-allowed);
        if((unsigned char)c>b->eval_peak) b->eval_peak=(unsigned char)c;
#endif
#ifdef JRE8BOS_APP
        if(*b->cursor==BASIC_INLINE_SINGLE) {
            memcpy(&real,b->cursor+1,4);
            b->cursor+=6;
        } else
#endif
        { value=decode(b->cursor+1); b->cursor+=4; }
    }
#ifdef JRE8BOS_APP
    else if((unsigned char)(c-'0')<10 || c=='.') real=b->host.math->literal(b);
#else
    else if(c>='0' && c<='9') {
        unsigned int n=basic_decimal(b);
        if(n==32768U && !negative) b->error=BASIC_RANGE;
        value=negative?(int)(-(int)(n-1)-1):(int)n; negative=0;
    }
#endif
    else if(letter(c)) {
#ifdef JRE8BOS_APP
        if(basic_parse_target(b,&target)) {
            real=basic_value_get(b,&target);
        }
#elif defined(_Z80)
        value=reference(b);
#else
        if(basic_parse_target(b,&target)) value=basic_value_get(b,&target);
#endif
    } else if(c=='(') {
        ++b->cursor;
#ifdef JRE8BOS_APP
        real=basic_result(b);
#else
        value=expression(b);
#endif
        spaces(b);
        if(!b->error) { if(*b->cursor!=')') b->error=BASIC_SYNTAX; else ++b->cursor; }
    } else b->error=c=='"'?BASIC_TYPE:BASIC_SYNTAX;
    --b->depth;
#ifdef JRE8BOS_APP
    if(!real) real=b->host.math->number(value);
    return negative && real?real^0x00800000UL:real;
#else
    if(negative) {
        if(value==(-32767-1)) { b->error=BASIC_RANGE; return 0; }
        return -value;
    }
    return value;
#endif
}
#endif

#if defined(JRE8BOS_APP) && !defined(BASIC_MATH_MODULE)
basic_single basic_result(register basic* b) {
    return b->host.math->evaluate(b,atom,basic_word);
}
int expression(register basic* b) {
    int n=0;
    basic_single result=basic_result(b);
    if(!b->error) b->error=b->host.math->integer(result,&n);
    return n;
}
#else
#ifdef BASIC_MATH_MODULE
/* Recursive calls use the same active image. After a yield, the next
 * top-level call binds the replacement image before reading any token. */
static basic_atom_fn atom;
static basic_match_fn match;
static basic_single scalars[26];
static unsigned char integer_name[26];
/* STR$ renders after evaluating its operand. Both string overlays use
 * this scratch without overwriting the outer expression being assembled. */
static char digits[149];
#define arithmetic_value basic_single
static int integer(basic* b,basic_single v) {
    int n=0;
    if(!b->error) b->error=basic_to_int(v,&n);
    return n;
}
static basic_single integer_operation(basic* b,basic_single left,basic_single right,char op) {
    int a=integer(b,left),v;
    v=integer(b,right);
    if(b->error) return 0;
    if(!v) { b->error=BASIC_DIVZERO; return 0; }
    if(v==-1) {
        if(op=='M') return 0;
        if(a==(-32767-1)) { b->error=BASIC_RANGE; return 0; }
    }
    if(op=='M') {
#ifdef _Z80
        a=a-(a/v)*v;
#else
        a%=v;
#endif
    } else a/=v;
    return basic_from_int(a);
}
#else
#define arithmetic_value int
#endif
#if defined(BASIC_MATH_MODULE) && defined(_Z80)
/* SDCC keeps all four precedence levels live during a subscript call.
 * Store pending operations in the numeric overlay instead. Within an
 * expression priorities increase strictly, so five slots per level suffice.
 * Atom callbacks may recursively enter dispatch, never a reduction. */
typedef struct {
    basic_single left;
    char op,second;
    unsigned char priority;
} numeric_frame;
static numeric_frame pending[5*BASIC_DEPTH];
static unsigned char top;
static basic_single current;
static unsigned char next_operator(basic* b,numeric_frame* next) {
    char op;
    spaces(b); op=*b->cursor;
    next->second=0;
    switch(op) {
    case '*': case '/': next->priority=5; break;
    case '\\': next->priority=4; break;
    case '+': case '-': next->priority=2; break;
    case '=': case '<': case '>':
        next->priority=1;
        if(b->cursor[1]=='=' || (op=='<' && b->cursor[1]=='>')) next->second=*++b->cursor;
        break;
    default:
        if(!match(b,"MOD")) return 0;
        next->op='M'; next->priority=3; return 1;
    }
    next->op=op; ++b->cursor; return 1;
}
#else
/* A backslash consumes a full multiplication/division term to its right.
 * Its recursive call disables backslash so chains stay left associative. */
static arithmetic_value product(register basic *b,unsigned char integer_division)
{
    arithmetic_value a=atom(b),v; char op;
    for(;;) {
        spaces(b); op=*b->cursor;
        if(b->error) return 0;
        if(integer_division && op=='\\') {
            ++b->cursor; v=product(b,0);
        } else if(op=='*' || op=='/') {
            ++b->cursor; v=atom(b);
        } else return a;
        if(b->error) return 0;
#ifdef BASIC_MATH_MODULE
        if(op=='\\') a=integer_operation(b,a,v,op);
        else b->error=basic_calculate(&a,v,op);
#else
        if(op=='*') a=checked(b,(long)a*v);
        else if(!v) { b->error=BASIC_DIVZERO; return 0; }
        else if(a==(-32767-1) && v==-1) { b->error=BASIC_RANGE; return 0; }
        else a=a/v;
#endif
    }
}
static arithmetic_value remainder_term(register basic* b) {
    arithmetic_value a=product(b,1),v;
    while(!b->error &&
#ifdef BASIC_MATH_MODULE
          match(b,"MOD")
#else
          word(b,"MOD")
#endif
    ) {
        v=product(b,1);
        if(b->error) return 0;
        if(!v) { b->error=BASIC_DIVZERO; return 0; }
#ifdef BASIC_MATH_MODULE
        a=integer_operation(b,a,v,'M');
#else
        if(v==-1) a=0;
#ifdef _Z80
        else a=a-(a/v)*v;
#else
        else a%=v;
#endif
#endif
    }
    return a;
}
static arithmetic_value sum(register basic *b)
{
    arithmetic_value a=remainder_term(b),v; char op;
    for(;;) {
        spaces(b); op=*b->cursor;
        if(b->error || (op!='+' && op!='-')) return a;
        ++b->cursor; v=remainder_term(b);
#ifdef BASIC_MATH_MODULE
        if(!b->error) b->error=basic_calculate(&a,v,op);
#else
        if(!b->error) a=checked(b,op=='+'?(long)a+v:(long)a-v);
#endif
    }
}
#endif
#if defined(BASIC_MATH_MODULE) && defined(_Z80)
static void reduce(basic* b) {
    numeric_frame* f=&pending[--top];
    if(f->priority==1)
        current=basic_compare(basic_order(f->left,current),f->op,f->second)?basic_from_int(-1):0;
    else if(f->op=='M' || f->op=='\\') current=integer_operation(b,f->left,current,f->op);
    else {
        b->error=basic_calculate(&f->left,current,f->op);
        current=f->left;
    }
}
static basic_single evaluate(basic* b) {
    unsigned char base=top;
    numeric_frame next;
    for(;;) {
        current=atom(b);
        if(b->error) break;
        if(!next_operator(b,&next)) next.priority=0;
        while(top>base && pending[top-1].priority>=next.priority && !b->error) reduce(b);
        if(b->error || !next.priority) break;
        if(top>=5*BASIC_DEPTH) { b->error=BASIC_RANGE; break; }
        next.left=current;
        pending[top++]=next;
    }
    top=base;
    return current;
}
#else
static arithmetic_value evaluate(register basic *b)
{
    arithmetic_value a=sum(b),v; char op,second=0;
    spaces(b); op=*b->cursor;
    if(b->error || (op!='=' && op!='<' && op!='>')) return a;
    ++b->cursor;
    if(*b->cursor=='=' || (op=='<' && *b->cursor=='>')) second=*b->cursor++;
    v=sum(b);
#ifdef BASIC_MATH_MODULE
    return basic_compare(basic_order(a,v),op,second)?basic_from_int(-1):0;
#else
    return basic_compare(a<v?-1:a>v?1:0,op,second);
#endif
}

#endif
#ifdef BASIC_MATH_MODULE
static basic_single dispatch(basic* b,basic_atom_fn primary,basic_match_fn test_word) {
    atom=primary; match=test_word;
    return evaluate(b);
}
#ifdef __CC65__
#pragma static-locals (on)
#endif
static basic_single literal(basic* b) {
    register const char* p=b->cursor;
    basic_single v=0;
    unsigned char dot=0,digits=0;
    int scale=0;
    unsigned char d;
    while(*p) {
        if(*p=='.' && !dot) dot=1;
        else {
            d=(unsigned char)(*p-'0');
            if(d>9) break;
            ++digits;
            if(dot) --scale;
            if(v<1000000UL) v=v*10+d;
            else ++scale;
        }
        ++p;
    }
    if(!digits) b->error=BASIC_SYNTAX;
    if((*p=='E' || *p=='e') && ((unsigned char)(p[1]-'0')<10 || p[1]=='-' || p[1]=='+')) {
        unsigned char negative=(unsigned char)(*++p=='-'),exponent=0;
        if(negative || *p=='+') ++p;
        if((unsigned char)(*p-'0')>=10) b->error=BASIC_SYNTAX;
        while((unsigned char)(*p-'0')<10) {
            /* Any larger exponent also saturates, even on the longest input. */
            if(exponent<20) exponent=(unsigned char)(exponent*10+(*p-'0'));
            ++p;
        }
        if(negative) scale-=exponent; else scale+=exponent;
    }
    b->cursor=p;
    v=basic_from_magnitude(v);
    while(v && scale && !b->error) {
        b->error=basic_calculate(&v,0x84200000UL,scale<0?'/':'*');
        if(scale<0) ++scale; else --scale;
    }
    return v;
}
#include "app_random.h"
/* String probes can revisit a token while measuring and copying one item.
 * A sample fits in the three positions reserved by its RND keyword. */
#ifdef __CC65__
#pragma static-locals (off)
#endif
static basic_single random_value(register basic* b,register unsigned char* cache) {
    basic_single arg=0x81000000UL; /* Omission acts like a positive argument. */
    unsigned int sample;
    spaces(b);
    if(*b->cursor=='(') {
        ++b->cursor;
        arg=evaluate(b); /* Recursive arguments share the active atom parser. */
        spaces(b);
        if(b->error) return 0;
        if(*b->cursor!=')') { b->error=BASIC_SYNTAX; return 0; }
        ++b->cursor;
    }
    if(cache && cache[0]) {
        sample=cache[1]|((unsigned int)cache[2]<<8);
    } else {
        if(arg&0x00800000UL)
            b->random_seed=(unsigned int)arg^(unsigned int)(arg>>16);
        if(arg) app_random_next(&b->random_seed);
        sample=b->random_seed;
        if(cache) {
            cache[0]=1;
            cache[1]=(unsigned char)sample;
            cache[2]=(unsigned char)(sample>>8);
        }
    }
    /* Divide the nonzero 16-bit state by 65536 via its exponent. */
    return basic_from_magnitude(sample)-0x10000000UL;
}
const basic_math_api app_overlay_api={dispatch,basic_from_int,basic_to_int,basic_calculate,literal,scalars,integer_name,basic_order,digits,random_value};
#else
int expression(register basic* b) { return evaluate(b); }
#endif
#endif

#if !defined(BASIC_MATH_MODULE) && !defined(BASIC_STRING_MODULE) && !defined(BASIC_IO_MODULE) && !defined(BASIC_MEMORY_MODULE)
void basic_assignment(register basic* b) {
    const char* p;
    spaces(b); p=b->cursor;
    /* Resolve all numeric targets on the same unwound evaluation stack. */
    b->request=(*p && p[1]=='$') || basic_token(p,"MID$") ?
        BASIC_REQUEST_ASSIGN : BASIC_REQUEST_NUMASSIGN;
}
void basic_numeric_assign(register basic* b) {
    basic_number value; basic_target target;
    if(!basic_parse_target(b,&target)) return; spaces(b);
    if(*b->cursor!='=') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor;
#ifdef JRE8BOS_APP
    value=basic_result(b);
#else
    value=expression(b);
#endif
    if(!b->error) basic_value_set(b,&target,value);
}
#endif
