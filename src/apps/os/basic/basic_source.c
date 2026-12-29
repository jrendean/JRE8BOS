#include "basic_io.h"
#include "app_overlay.h"
#include "basic_runtime.h"
#include "basic_commands.h"
#include <string.h>

/* The value engine still indexes single letter slots. Lower names only in
 * the execution copy. Keeping every record the same width preserves source
 * positions held by DATA, GOSUB and loop frames. */
#define NAME_BYTES BASIC_GW_NAME_BYTES
typedef struct { unsigned char used[2]; char name[2][26][NAME_BYTES]; } dictionary;
typedef char dictionary_fits[(BASIC_PROGRAM_BYTES+sizeof(dictionary)==BASIC_GW_ARRAY_START)?1:-1];
static dictionary symbols;
/* Conversion runs before evaluation, with no string or clock message live.
 * Store copies use b->io, so these two windows never touch the cache tail. */
#define source ((char*)APP_OVERLAY_SCRATCH)
#define candidate (source+BASIC_LINE_BYTES)
typedef char source_fits[(BASIC_LINE_BYTES+NAME_BYTES<=APP_OVERLAY_SCRATCH_BYTES-APP_OVERLAY_CACHE_SCRATCH_BYTES)?1:-1];
#define KEYWORD(name,action) name "\0"
static const char keywords[]=BASIC_COMMANDS(KEYWORD)
    "THEN\0TO\0STEP\0OPEN\0OUTPUT\0APPEND\0FILES\0AS\0LCD\0CLEAR\0LOCATE\0"
    "LOAD\0SAVE\0RUN\0NEW\0LIST\0"
    "POLL\0FRAME\0SCREEN\0CLS\0COLOR\0PSET\0LINE\0PALETTE\0SOUND\0MUTE\0EFFECT\0"
    "LEFT$\0RIGHT$\0MID$\0STR$\0CHR$\0INKEY$\0DATE$\0TIME$\0"
    "LEN\0ASC\0VAL\0DEVICE\0STICK\0STRIG\0MOUSE\0EOF\0ABS\0SGN\0RND\0MOD\0INT\0FIX\0CSNG\0CINT\0";
#undef KEYWORD
static unsigned char alpha(char c) { return (unsigned char)((c&0xdf)-'A')<26; }
static unsigned char digit(char c) { return (unsigned char)(c-'0')<10; }
static char upper(char c) { return alpha(c)?(char)(c&0xdf):c; }
static char* spaces(char* p) { while(*p==' ' || *p=='\t') ++p; return p; }
static unsigned char reserved(const char* name) {
    const char* p=keywords;
    while(*p) {
        if(*p==*name && !strcmp(p,name)) return 1;
        while(*p++) {}
    }
    return 0;
}
static unsigned char bind_name(basic* b,unsigned char type,char* at,const char* end) {
    unsigned char i,integer=(unsigned char)(end[-1]=='%');
    for(i=0;i<symbols.used[type];++i)
        if(!strcmp(symbols.name[type][i],candidate)) break;
    if(i==26) return BASIC_FULL;
    if(i==symbols.used[type]) {
        strcpy(symbols.name[type][i],candidate);
        ++symbols.used[type];
    }
    *at++=(char)('A'+i);
    if(type) *at++='$';
    else b->host.math->integer_name[i]=integer;
    while(at<end) *at++=' ';
    return 0;
}
/* Base-prefixed integers fit in the original token span, including the sign
 * on high-bit values. Keep DATA fields and quoted source out of this pass. */
static unsigned char radix(char** position) {
    char* start=*position;
    char* p=start+1;
    char* first;
    char digits[6];
    unsigned int value=0;
    unsigned char base=8,d,n=0;
    if(upper(*p)=='H') { base=16; ++p; }
    else if(upper(*p)=='O') ++p;
    first=p;
    while(digit(*p) || (upper(*p)>='A' && upper(*p)<='F')) {
        d=digit(*p)?(unsigned char)(*p-'0'):(unsigned char)(upper(*p)-'A'+10);
        if(d>=base) return BASIC_SYNTAX;
        if(value>65535U/base) return BASIC_RANGE;
        value=value*base+d; ++p;
    }
    if(p==first) return BASIC_SYNTAX;
    if(*p=='%') ++p;
    *position=p;
    if(value&0x8000U) { *start++='-'; value=(unsigned int)(65535U-value+1U); }
    do { digits[n++]=(char)('0'+value%10); value/=10; } while(value);
    if(n>p-start) return BASIC_RANGE;
    while(n) *start++=digits[--n];
    while(start<p) *start++=' ';
    return 0;
}
static unsigned char lower_line(basic* b,char* p) {
    char* start;
    unsigned char n,type,error;
    while(*p) {
        if(*p=='"') {
            ++p; while(*p && *p!='"') ++p;
            if(*p) ++p;
        } else if(*p=='\'') { while(*p) *p++=' '; break; }
        else if(*p=='&') {
            error=radix(&p); if(error) return error;
        } else if(digit(*p) || *p=='.') {
            while(digit(*p)) ++p;
            if(*p=='.') { ++p; while(digit(*p)) ++p; }
            /* Keep the exponent marker out of the variable dictionary. */
            if(upper(*p)=='E' && (digit(p[1]) || p[1]=='+' || p[1]=='-')) {
                ++p;
                if(*p=='+' || *p=='-') ++p;
                while(digit(*p)) ++p;
            }
            if(*p=='%' || *p=='!') *p++=' ';
        } else if(alpha(*p)) {
            start=p; n=0;
            do {
                if(n<40) candidate[n++]=upper(*p);
                ++p;
            } while(alpha(*p) || digit(*p) || *p=='.');
            type=(unsigned char)(*p=='$');
            if(type || *p=='%') candidate[n++]=*p++;
            candidate[n]=0;
            if(!strcmp(candidate,"REM")) return 0;
            if(!strcmp(candidate,"DATA")) {
                unsigned char quoted=0;
                while(*p && (quoted || *p!=':')) { if(*p=='"') quoted^=1; ++p; }
            } else if(!reserved(candidate)) {
                if(*p=='#') return BASIC_UNSUPPORTED;
                if(*p=='!') ++p;
                error=bind_name(b,type,start,p); if(error) return error;
            }
        } else ++p;
    }
    return 0;
}
static unsigned char convert_program(register basic* b) {
    unsigned int at=0,n;
    unsigned char i,error;
    while(at<b->used) {
        if(b->host.cancel && b->host.cancel()) return BASIC_BREAK;
        n=b->used-at;
        if(n>BASIC_LINE_BYTES) n=BASIC_LINE_BYTES;
        if(!basic_store_read(b,b->active,at,source,n)) return BASIC_IO;
        for(i=0;i<n && source[i]!='\n';++i) {}
        if(i==n) return BASIC_FULL;
        source[i]=0; error=lower_line(b,source); if(error) return error;
        source[i]='\n';
        if(!basic_store_write(b,((basic_runtime*)b)->gw_store,at,source,i+1)) return BASIC_IO;
        at+=i+1;
    }
    return 0;
}
static void exchange(basic_runtime* r) {
    unsigned char previous=r->interpreter.active;
    r->interpreter.active=r->gw_store;
    r->gw_store=previous;
    r->gw_swapped^=1;
}
static unsigned char direct(const char* p,const char* name) {
    while(*name) if(upper(*p++)!=*name++) return 0;
    return (unsigned char)(!*p || *p==' ' || *p=='\t' || *p=='"');
}
static unsigned char command(register basic_runtime* r) {
    basic* b=&r->interpreter;
    char* p=spaces(b->text);
    unsigned char error,run;
    if(r->gw_store==BASIC_NO_STORE) r->gw_swapped=0;
    if(r->gw_swapped) exchange(r);
    /* Source editing, listing and file operations always use ASCII source. */
    r->module_kind=digit(*p);
    if(r->module_kind || !*p) return 0;
    if(direct(p,"LIST") || direct(p,"SAVE") || direct(p,"LOAD")) return 0;
    run=direct(p,"RUN");
    if(run) {
        char* tail=spaces(p+3);
        while(digit(*tail)) ++tail;
        if(*spaces(tail)) return BASIC_SYNTAX;
    }
    if(r->gw_store==BASIC_NO_STORE) {
        if(!basic_store_create("BASIC-GW",BASIC_GW_BYTES,&r->gw_store)) return BASIC_FULL;
        memset(symbols.used,0,sizeof symbols.used);
    } else if(!run && !basic_store_read(b,r->gw_store,BASIC_PROGRAM_BYTES,(char*)&symbols,sizeof symbols)) return BASIC_IO;
    if(run || direct(p,"NEW")) memset(symbols.used,0,sizeof symbols.used);
    error=run?convert_program(b):lower_line(b,p);
    if(error) return error;
    if(!basic_store_write(b,r->gw_store,BASIC_PROGRAM_BYTES,(const char*)&symbols,sizeof symbols)) return BASIC_IO;
    if(run && b->used) exchange(r);
    return 0;
}
void basic_source_submit(basic* b) {
    b->line=0; b->clock_resume=b->stopped=b->error=b->running=0; b->pending=BASIC_PENDING_SUBMIT;
    b->error=command((basic_runtime*)b);
    b->request=BASIC_REQUEST_COMMIT;
}
