#include "basic_string.h"
#include "basic_value.h"
#include "app_capabilities.h"
/* Reversed decimal bytes shared by PRINT and STR$; at most six bytes. */
unsigned char basic_format_number(int number,char* digits) {
    unsigned int magnitude; unsigned char i=0;
    magnitude=number<0?(unsigned int)(-(number+1))+1:(unsigned int)number;
    do { digits[i++]=(char)('0'+magnitude%10); magnitude/=10; } while(magnitude);
    if(number<0) digits[i++]='-';
    return i;
}
#include <string.h>
typedef struct { const char* base; unsigned char seen[10],empty[10],sample[80]; } input_cache;
#ifdef JRE8BOS_APP
#define key_cache (*(input_cache*)(0x4000U+sizeof(basic_string_mail)))
typedef char input_cache_fits[(sizeof(input_cache)+sizeof(basic_string_mail)<=512)?1:-1];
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
static unsigned char expect(basic* b,char c) {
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
static unsigned char read_bytes(basic* b,unsigned int at,char* data,unsigned int n) {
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
    if(count>255U) return n;
    if((unsigned char)count<n) n=(unsigned char)count;
    return n;
}
static int numeric(basic* b,unsigned char depth) {
    unsigned char old=b->depth; int result;
    b->depth=(unsigned char)(depth+1); result=basic_expression(b); b->depth=old;
    return result;
}
static unsigned int function(basic* b,unsigned char depth,unsigned char kind,
                             unsigned int skip,unsigned int count,char* out) {
    const char *argument,*end; unsigned int length,start=0,n; int first,amount=32767;
    if(!expect(b,'(')) return 0;
    argument=b->cursor; length=expression(b,(unsigned char)(depth+1),0,0,0);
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
    end=b->cursor; n=clipped(length,start,(unsigned int)amount);
    count=clipped(n,skip,count);
    if(count) {
        b->cursor=argument;
        (void)expression(b,(unsigned char)(depth+1),start+skip,count,out);
        b->cursor=end;
    }
    return n;
}
static unsigned char constructor(basic* b) {
    if(basic_word(b,"CHR$")) return 1;
    if(basic_word(b,"STR$")) return 2;
    return 0;
}
static unsigned int inkey(basic* b,unsigned int skip,unsigned int count,char* out) {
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
static unsigned int atom(basic* b,unsigned char depth,unsigned int skip,unsigned int count,char* out) {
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
        int number; char digits[7];
        unsigned char character,i;
        if(!expect(b,'(')) return 0;
        number=numeric(b,depth); if(b->error || !expect(b,')')) return 0;
        if(kind==1) {
            if(number<0 || number>255) { b->error=BASIC_RANGE; return 0; }
            character=(unsigned char)number; length=1;
            if(clipped(1,skip,count)) *out=(char)character;
        } else {
            i=basic_format_number(number,digits);
            length=i; n=clipped(length,skip,count);
            while(n--) *out++=digits[length-1-skip++];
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
static unsigned int expression(basic* b,unsigned char depth,unsigned int skip,unsigned int count,char* out) {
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
void basic_string_print(basic* b) {
    unsigned int length,i;
    length=expression(b,b->depth,0,255,basic_string_buffer);
    if(!b->error) for(i=0;i<length;++i) b->host.putc(basic_string_buffer[i]);
}
void basic_string_assign(basic* b) {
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
    length=expression(b,b->depth,0,255,basic_string_buffer); basic_spaces(b);
    if(b->error) return;
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    basic_string_stage(b,&target,length,start,count,mid);
}
int basic_string_number(basic* b,unsigned char kind) {
    char buffer[64]; const char *argument,*end; unsigned int length,i,n=0,d;
    unsigned char negative=0,state=0,c;
    if(!expect(b,'(')) return 0;
    if(kind>=5) {
        n=(unsigned int)basic_expression(b);
        if(b->error || !expect(b,')')) return 0;
        if((kind<7 && (n<1 || n>4)) || (kind==7 && n>4)) { b->error=BASIC_RANGE; return 0; }
        if(!b->host.device) { b->error=BASIC_UNSUPPORTED; return 0; }
        if(kind==5) --n; else if(kind==6) n+=3; else n+=8;
        return b->host.device((unsigned char)n);
    }
    if(kind==4) {
        /* DEVICE reads the shared declaration, without probing peripherals. */
        n=(unsigned int)basic_expression(b);
        if(b->error || !expect(b,')')) return 0;
        if(n>6) { b->error=BASIC_RANGE; return 0; }
        return app_capabilities_default()->declared & (1u<<n) ? -1 : 0;
    }
    argument=b->cursor;
    length=expression(b,b->depth,0,kind==1?0:kind==2?1:64,buffer);
    if(b->error || !expect(b,')')) return 0;
    end=b->cursor;
    if(kind==1) return (int)length;
    if(kind==2) {
        if(!length) { b->error=BASIC_RANGE; return 0; }
        return (unsigned char)buffer[0];
    }
    for(i=0;i<length;++i) {
        if(i && !(i&63U)) {
            b->cursor=argument;
            (void)expression(b,b->depth,i,64,buffer); b->cursor=end;
            if(b->error) return 0;
        }
        c=(unsigned char)buffer[i&63U];
        if(!state) {
            if(c==' ' || c=='\t') continue;
            state=1;
            if(c=='+' || c=='-') { negative=(unsigned char)(c=='-'); continue; }
        }
        if(c<'0' || c>'9') break;
        d=(unsigned int)(c-'0');
        if(n>3276U || (n==3276U && d>(negative?8U:7U))) { b->error=BASIC_RANGE; return 0; }
        n=n*10+d;
    }
    if(negative) return n==32768U?(-32767-1):-(int)n;
    return (int)n;
}

/* Probe without allocating or emitting bytes. A grouped comparison belongs to
 * the numeric parser; a grouped string remains a string PRINT item. */
unsigned char basic_string_value(basic* b) {
    const char* start=b->cursor; unsigned char error,peak=b->eval_peak,result=0;
    if(!basic_string_start(start)) return 0;
    (void)expression(b,b->depth,0,0,0); basic_spaces(b);
    error=b->error;
    if(!error) result=(*b->cursor=='=' || *b->cursor=='<' || *b->cursor=='>')?2:1;
    if(error==BASIC_SYNTAX || error==BASIC_TYPE) b->error=0;
    b->cursor=start; b->eval_peak=peak; return result;
}int basic_string_compare(basic* b) {
    const char *left=b->cursor,*right,*end; char first[32],second[32];
    unsigned int a,z,i,n,at=0; int order=0; char op,extra=0;
    a=expression(b,b->depth,0,0,0); basic_spaces(b);
    if(b->error) return 0;
    op=*b->cursor;
    if(op!='=' && op!='<' && op!='>') { b->error=BASIC_TYPE; return 0; }
    ++b->cursor;
    if(*b->cursor=='=' || (op=='<' && *b->cursor=='>')) extra=*b->cursor++;
    right=b->cursor; z=expression(b,b->depth,0,0,0); end=b->cursor;
    while(!b->error && !order && at<a && at<z) {
        n=a-at; if(n>z-at) n=z-at; if(n>32) n=32;
        b->cursor=left; (void)expression(b,b->depth,at,n,first);
        if(b->error) break;
        b->cursor=right; (void)expression(b,b->depth,at,n,second);
        for(i=0;i<n && !order;++i)
            if((unsigned char)first[i]!=(unsigned char)second[i])
                order=(unsigned char)first[i]<(unsigned char)second[i]?-1:1;
        at+=n;
    }
    b->cursor=end;
    if(b->error) return 0;
    if(!order) order=a<z?-1:a>z?1:0;
    if(op=='=') return order==0?-1:0;
    if(op=='<') return (extra=='='?order<=0:extra=='>'?order!=0:order<0)?-1:0;
    return (extra=='='?order>=0:order>0)?-1:0;
}
