#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
#include "basic_string.h"
#include "basic_value.h"
#include "app_capabilities.h"
#include "app_random.h"
#ifndef JRE8BOS_APP
/* The standalone integer fixtures keep their own formatter. */
unsigned char basic_format_number(int number,char* digits) {
    unsigned int magnitude; unsigned char i=0;
    magnitude=number<0?0U-(unsigned int)number:(unsigned int)number;
    do { digits[i++]=(char)('0'+magnitude%10); magnitude/=10; } while(magnitude);
    if(number<0) digits[i++]='-';
    return i;
}
#endif
#include <string.h>
typedef struct { const char* base; unsigned char seen[10],empty[10],sample[80]; } input_cache;
#ifdef JRE8BOS_APP
#define key_cache (*(input_cache*)(0x4000U+sizeof(basic_string_mail)))
typedef char input_cache_fits[(sizeof(input_cache)+sizeof(basic_string_mail)<=BASIC_CLOCK_OFFSET)?1:-1];
#else
static input_cache key_cache;
#endif
void basic_input_cache_reset(const char* base) {
    key_cache.base=base; memset(key_cache.seen,0,sizeof key_cache.seen+sizeof key_cache.empty);
}
/* Evaluate lengths and copy only a requested window. Function arguments are
 * validated first, then reparsed for their selected bytes. This avoids a
 * second 255-byte buffer per nesting level and preserves concatenation space. */
static unsigned int expression(basic*,unsigned char,unsigned int,unsigned int,char*);
static unsigned char expect(register basic* b,char c) {
    basic_spaces(b);
    if(*b->cursor!=c) { b->error=BASIC_SYNTAX; return 0; }
    ++b->cursor; return 1;
}
unsigned char basic_string_start(const char* p) {
    for(;;) {
        while(*p==' ' || *p=='\t') ++p;
        if(*p!='(') break; ++p;
    }
    if(*p=='"') return 1;
    while(basic_letter(*p)) ++p;
    return (unsigned char)(*p=='$');
}
static unsigned char read_bytes(register basic* b,unsigned int at,char* data,unsigned int n) {
    if(!b->host.read(b,b->string_store,at,data,n)) { b->error=BASIC_IO; return 0; }
    return 1;
}
/* Every actual string length is <=255. Compare byte operands explicitly:
 * SDCC's optimized word comparison after subtracting skip omitted a high-byte
 * reload. Wide skip/count values are handled before narrowing. */
static unsigned int clipped(unsigned int length,unsigned int skip,unsigned int count) {
    unsigned char n;
    if(skip>255U) return 0;
    if((unsigned char)skip>=(unsigned char)length) return 0;
    n=(unsigned char)((unsigned char)length-(unsigned char)skip);
    if(count>255U || (unsigned char)count>=n) return n;
    return (unsigned char)count;
}
static int numeric(register basic* b,unsigned char depth) {
    unsigned char old=b->depth; int result;
    b->depth=(unsigned char)(depth+1); result=basic_expression(b); b->depth=old;
    return result;
}
static unsigned int function(register basic* b,unsigned char depth,unsigned char kind,
                             unsigned int skip,unsigned int count,char* out) {
    const char *argument,*end; unsigned int start=0; unsigned char length,n; int first,amount=32767;
    if(!expect(b,'(')) return 0;
    argument=b->cursor; length=(unsigned char)expression(b,(unsigned char)(depth+1),0,0,0);
    if(b->error || !expect(b,',')) return 0;
    first=numeric(b,depth); if(b->error) return 0;
    if(kind==3) {
        basic_spaces(b);
        if(*b->cursor==',') { ++b->cursor; amount=numeric(b,depth); if(b->error) return 0; }
        if(first<1 || amount<0) { b->error=BASIC_RANGE; return 0; }
        start=(unsigned int)first-1;
    } else {
        if(first<0) { b->error=BASIC_RANGE; return 0; }
        amount=first;
        if(kind==2 && (unsigned int)amount<length) start=length-(unsigned int)amount;
    }
    if(!expect(b,')')) return 0;
    end=b->cursor; n=(unsigned char)clipped(length,start,(unsigned int)amount);
    count=clipped(n,skip,count);
    if(count) {
        b->cursor=argument;
        (void)expression(b,(unsigned char)(depth+1),start+skip,count,out);
        b->cursor=end;
    }
    return n;
}
static unsigned char constructor(register basic* b) {
    if(basic_word(b,"CHR$")) return 1;
    if(basic_word(b,"STR$")) return 2;
#ifdef JRE8BOS_APP
    if(basic_word(b,"DATE$")) return 3;
    if(basic_word(b,"TIME$")) return 4;
#endif
    return 0;
}
static unsigned int inkey(register basic* b,unsigned int skip,unsigned int count,char* out) {
    unsigned int offset=(unsigned int)(b->cursor-6-key_cache.base);
    unsigned char mask,index; int key;
    if(offset>=80) { b->error=BASIC_FULL; return 0; }
    basic_spaces(b);
    if(*b->cursor=='(') { ++b->cursor; if(!expect(b,')')) return 0; }
    if(!b->host.key) { b->error=BASIC_UNSUPPORTED; return 0; }
    index=(unsigned char)(offset>>3); mask=(unsigned char)(1u<<(offset&7));
    if(!(key_cache.seen[index]&mask)) {
        key=b->host.key();
        if(key==3) { b->error=BASIC_BREAK; return 0; }
        key_cache.seen[index]|=mask;
        if(key<0) key_cache.empty[index]|=mask;
        else key_cache.sample[offset]=(unsigned char)key;
    }
    if(key_cache.empty[index]&mask) return 0;
    if(clipped(1,skip,count)) *out=(char)key_cache.sample[offset];
    return 1;
}
#ifdef JRE8BOS_APP
/* The RTC overlay must run before evaluating RND, INKEY$ or any assignment.
 * Ignore quoted examples and inline numeric bytes. Each evaluation uses one
 * snapshot, even for repeated length probes and substring comparisons. */
unsigned char basic_clock_needed(register basic* b,unsigned char request) {
    const char* p=b->cursor;
    if(b->clock_resume) { b->clock_resume=0; return 0; }
    basic_clock_message.valid=0;
    while(*p && *p!=':') {
        if((unsigned char)*p==BASIC_INLINE_NUMBER || (unsigned char)*p==BASIC_INLINE_SINGLE) { p+=BASIC_INLINE_SIZE(p); continue; }
        if(*p=='"') {
            ++p; while(*p && *p!='"') ++p;
            if(*p) ++p;
        } else if(basic_letter(*p)) {
            if(basic_token(p,"DATE$") || basic_token(p,"TIME$")) {
                b->clock_resume=request;
                b->request=BASIC_REQUEST_CLOCK; return 1;
            }
            do { ++p; } while(basic_letter(*p));
        } else ++p;
    }
    return 0;
}
#endif
static unsigned int atom(register basic* b,unsigned char depth,unsigned int skip,unsigned int count,char* out) {
    const char* start; unsigned int length=0,at,n; unsigned char size,kind=0; basic_string_target reference;
    basic_spaces(b);
    if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return 0; }
    if(depth>=BASIC_DEPTH) { b->error=BASIC_RANGE; return 0; }
    if(depth+1>b->eval_peak) b->eval_peak=(unsigned char)(depth+1);
    if(*b->cursor=='(') {
        ++b->cursor; length=expression(b,(unsigned char)(depth+1),skip,count,out);
        if(!b->error) (void)expect(b,')');
    } else if(*b->cursor=='"') {
        start=++b->cursor;
        while(*b->cursor && *b->cursor!='"') ++b->cursor;
        if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return 0; }
        length=(unsigned int)(b->cursor-start); ++b->cursor;
        n=clipped(length,skip,count); if(n) memcpy(out,start+skip,n);
    } else if(basic_letter(*b->cursor) && b->cursor[1]=='$') {
        unsigned char old=b->depth,valid;
        b->depth=(unsigned char)(depth+1); valid=basic_string_target_parse(b,&reference); b->depth=old;
        if(!valid || !basic_string_record(b,&reference,&at,&size)) return 0;
        length=size; n=clipped(length,skip,count);
        if(n && !read_bytes(b,at+1+skip,out,n)) return 0;
    } else if(basic_word(b,"INKEY$")) return inkey(b,skip,count,out);
    else if((kind=constructor(b))!=0) {
        int number;
#ifdef JRE8BOS_APP
        /* Rendering happens after the inner expression completes. The buffer
         * is disjoint from any partially assembled string or array value. */
        char* digits=b->host.math->digits;
#else
        char digits[7]; unsigned char i;
#endif
        unsigned char character;
#ifdef JRE8BOS_APP
        if(kind>=3) {
            if(!basic_clock_message.valid) { b->error=BASIC_UNSUPPORTED; return 0; }
            length=kind==3?10:8;
            n=clipped(length,skip,count);
            if(n) memcpy(out,(kind==3?basic_clock_message.date:basic_clock_message.time)+skip,n);
            return length;
        }
#endif
        if(!expect(b,'(')) return 0;
#ifdef JRE8BOS_APP
        if(kind==2) {
            unsigned char old=b->depth;
            basic_single v;
            b->depth=(unsigned char)(depth+1); v=basic_result(b); b->depth=old;
            if(b->error || !expect(b,')')) return 0;
            /* STR$ reserves a sign position even for a nonnegative value. */
            at=(unsigned int)((v&0x00800000UL)==0);
            digits[0]=' ';
            length=at+basic_real_format(v,digits+at);
            n=clipped(length,skip,count);
            if(n) memcpy(out,digits+skip,n);
            return length;
        }
#endif
        number=numeric(b,depth); if(b->error || !expect(b,')')) return 0;
        if(kind==1) {
            if((unsigned int)number>255) { b->error=BASIC_RANGE; return 0; }
            character=(unsigned char)number; length=1;
            if(clipped(1,skip,count)) *out=(char)character;
#ifndef JRE8BOS_APP
        } else {
            i=basic_format_number(number,digits);
            length=i; n=clipped(length,skip,count);
            while(n--) *out++=digits[length-1-skip++];
#endif
        }
    } else {
        kind=0; if(basic_word(b,"LEFT$")) kind=1;
        else if(basic_word(b,"RIGHT$")) kind=2;
        else if(basic_word(b,"MID$")) kind=3;
        if(kind) return function(b,depth,kind,skip,count,out);
        b->error=(*b->cursor=='+' || *b->cursor=='-' || (*b->cursor>='0' && *b->cursor<='9') || basic_letter(*b->cursor))?BASIC_TYPE:BASIC_SYNTAX;
    }
    return length;
}
static unsigned int expression(register basic* b,unsigned char depth,unsigned int skip,unsigned int count,char* out) {
    unsigned int used=0,offset,n,take;
    for(;;) {
        offset=skip>used?skip-used:0;
        n=atom(b,depth,offset,count,out); if(b->error) return 0;
        if(used+n>255U) { b->error=BASIC_STRING_LONG; return 0; }
        take=clipped(n,offset,count);
        if(take) { out+=take; count-=take; }
        used+=n; basic_spaces(b);
        if(*b->cursor!='+') return used;
        ++b->cursor;
    }
}
#ifndef BASIC_EXT_MODULE
unsigned int basic_string_format(register basic* b) {
    return expression(b,b->depth,0,255,basic_string_buffer);
}
void basic_string_assign(register basic* b) {
    unsigned int length,start=1,count=255; int number; unsigned char mid=0;
    basic_string_target target;
    basic_spaces(b);
    if(basic_word(b,"MID$")) {
        mid=1; if(!expect(b,'(')) return;
    }
    if(!basic_string_target_parse(b,&target)) return;
    if(mid) {
        if(!expect(b,',')) return;
        number=basic_expression(b); if(b->error) return;
        if(number<1) { b->error=BASIC_RANGE; return; } start=(unsigned int)number;
        basic_spaces(b);
        if(*b->cursor==',') {
            ++b->cursor; number=basic_expression(b); if(b->error) return;
            if(number<0) { b->error=BASIC_RANGE; return; } count=(unsigned int)number;
        }
        if(!expect(b,')')) return;
    }
    if(!expect(b,'=')) return;
    length=expression(b,b->depth,0,255,basic_string_buffer);
    if(b->error) return;
    /* The request driver validates the ending before any staged value is
     * committed; share that check with PRINT rather than checking twice. */
    basic_string_stage(b,&target,length,start,count,mid);
}
#endif
static int numeric_function(register basic* b,unsigned char kind) {
    unsigned int n; const char* start=b->cursor-3;
    unsigned char peak=b->eval_peak;
    if(kind==11) b->eval_peak=b->depth;
    if(!expect(b,'(')) return 0;

    n=(unsigned int)basic_expression(b);
    if(b->error || !expect(b,')')) return 0;
#ifndef JRE8BOS_APP
    if(kind==9) {
        if((int)n==(-32767-1)) goto range;
        return (int)n<0?-(int)n:(int)n;
    }
    if(kind==10) return (int)n<0?-1:n?1:0;
#endif
    if(kind>=12) return (int)n;
    if(kind==11) {
        if(!n || n>32767U) goto range;
        n=app_random_next(&b->random_seed)%n;
        basic_inline_number((char*)start,b->cursor,(int)n,
            (unsigned char)(BASIC_DEPTH-b->eval_peak+b->depth));
        if(peak>b->eval_peak) b->eval_peak=peak;
        return (int)n;
    }
    if(kind==4) {
        if(n>6) goto range;
        return app_capabilities_default()->declared & (1u<<n) ? -1 : 0;
    }
    if(n>4 || (!n && kind!=7) || (kind==8 && n>2)) goto range;
    if(!b->host.device) { b->error=BASIC_UNSUPPORTED; return 0; }
    if(kind==5) --n; else if(kind==6) n+=3; else n+=kind==8?12:8;
    return b->host.device((unsigned char)n);

range: b->error=BASIC_RANGE; return 0;
}
#ifdef JRE8BOS_APP
basic_single basic_string_number(register basic* b,unsigned char kind) {
    char buffer[33];
    const char *saved,*source;
    register unsigned char length;
    unsigned char sign;
    basic_single value;
    if((unsigned char)(kind-4)<5 || kind==11 || kind==15)
        return b->host.math->number(numeric_function(b,kind));
    if(!expect(b,'(')) return 0;
    if(kind>3) {
        value=basic_result(b);
        if(b->error || !expect(b,')')) return 0;
        if(kind==9) return value&0xff7fffffUL;
        if(kind==10) return value?(value&0x00800000UL)|0x81000000UL:0;
        if(kind==14) return value;
        /* Exponent 129 has its units bit at the implied leading bit.
         * All representable values at exponent 152 or above are integral. */
        {
            unsigned char e=(unsigned char)(value>>24);
            basic_single whole;
            if(e>=152) return value;
            whole=e<129?0:value&(0xffffffffUL<<(152-e));
            if(kind==12 && (value&0x00800000UL) && whole!=value)
                b->error=b->host.math->apply(&whole,0x81000000UL,'-');
            return whole;
        }
    }
    source=b->cursor;
    length=(unsigned char)expression(b,b->depth,0,kind==1?0:kind==2?1:32,buffer);
    if(b->error || !expect(b,')')) return 0;
    if(kind!=3) {
        if(kind==2) {
            if(!length) { b->error=BASIC_RANGE; return 0; }
            length=(unsigned char)buffer[0];
        }
        return b->host.math->number(length);
    }
    saved=b->cursor;
    {
        unsigned char skip=0;
        do {
            buffer[length>32?32:length]=0;
            b->cursor=buffer; basic_spaces(b);
            /* A sign or decimal point in the last position of a window
             * still belongs to the following digits. Slide by the spaces
             * consumed, leaving a full numeric field at the next pass. */
            if(length<=32 || b->cursor==buffer) break;
            sign=(unsigned char)(b->cursor-buffer);
            skip+=sign; length-=sign;
            b->cursor=source;
            (void)expression(b,b->depth,skip,32,buffer);
        } while(!b->error);
    }
    sign=(unsigned char)*b->cursor;
    if(sign=='-' || sign=='+') ++b->cursor;
    value=b->host.math->literal(b);
    b->cursor=saved;
    if(b->error==BASIC_SYNTAX) b->error=BASIC_OK;
    if(sign=='-' && value) value|=0x00800000UL;
    return value;
}
#else
int basic_string_number(register basic* b,unsigned char kind) {
    char buffer[32]; const char *argument,*end; unsigned int n=0;
    unsigned char length,i,negative=0,state=0,c,d;
    if(kind>=4) return numeric_function(b,kind);
    if(!expect(b,'(')) return 0;
    argument=b->cursor;
    length=(unsigned char)expression(b,b->depth,0,kind==1?0:kind==2?1:sizeof buffer,buffer);
    if(b->error || !expect(b,')')) return 0;
    end=b->cursor;
    if(kind==1) return (int)length;
    if(kind==2) {
        if(!length) goto range;
        return (unsigned char)buffer[0];
    }
    for(i=0;i<length;++i) {
        if(i && !(i&(sizeof buffer-1))) {
            b->cursor=argument;
            (void)expression(b,b->depth,i,sizeof buffer,buffer); b->cursor=end;
            if(b->error) return 0;
        }
        c=(unsigned char)buffer[i&(sizeof buffer-1)];
        if(!state) {
            if(c==' ' || c=='\t') continue;
            state=1;
            if(c=='+' || c=='-') { negative=(unsigned char)(c=='-'); continue; }
        }
        if(c<'0' || c>'9') break;
        d=(unsigned int)(c-'0');
        if(n>3276U || (n==3276U && d>(negative?8U:7U))) goto range;
        n=n*10+d;
    }
    if(negative) return n==32768U?(-32767-1):-(int)n;
    return (int)n;
range: b->error=BASIC_RANGE; return 0;
}
#endif

/* Probe without allocating or emitting bytes. A grouped comparison belongs to
 * the numeric parser; a grouped string remains a string PRINT item. */
unsigned char basic_string_value(register basic* b) {
    const char* start=b->cursor; unsigned char error,peak=b->eval_peak,result=0;
    if(!basic_string_start(start)) return 0;
    (void)expression(b,b->depth,0,0,0); basic_spaces(b);
    error=b->error;
    if(!error) result=(*b->cursor=='=' || *b->cursor=='<' || *b->cursor=='>')?2:1;
    if(error==BASIC_SYNTAX || error==BASIC_TYPE) b->error=0;
    b->cursor=start; b->eval_peak=peak; return result;
}int basic_string_compare(register basic* b) {
    const char *left=b->cursor,*right,*end; char first[32],second[32];
    /* Completed string expressions are bounded to 255 bytes. Keep only
     * their lengths/chunk indexes narrow; user offsets stay full width. */
    unsigned char a,z,n,at=0; int order=0; char op,extra=0;
#ifdef _Z80
    unsigned char i;
#endif
    a=(unsigned char)expression(b,b->depth,0,0,0); basic_spaces(b);
    if(b->error) return 0;
    op=*b->cursor;
    if(op!='=' && op!='<' && op!='>') { b->error=BASIC_TYPE; return 0; }
    ++b->cursor;
    if(*b->cursor=='=' || (op=='<' && *b->cursor=='>')) extra=*b->cursor++;
    right=b->cursor; z=(unsigned char)expression(b,b->depth,0,0,0); end=b->cursor;
    while(!b->error && !order && at<a && at<z) {
        n=a-at; if(n>z-at) n=z-at; if(n>32) n=32;
        b->cursor=left; (void)expression(b,b->depth,at,n,first);
        if(b->error) break;
        b->cursor=right; (void)expression(b,b->depth,at,n,second);
#ifdef _Z80
        /* Retain explicit unsigned ordering with the Z80 C runtime. */
        for(i=0;i<n && !order;++i)
            if((unsigned char)first[i]!=(unsigned char)second[i])
                order=(unsigned char)first[i]<(unsigned char)second[i]?-1:1;
#else
        order=memcmp(first,second,n);
#endif
        at+=n;
    }
    b->cursor=end;
    if(b->error) return 0;
    if(!order) order=a<z?-1:a>z?1:0;
    return basic_compare(order,op,extra);
}
