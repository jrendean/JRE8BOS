#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
#endif
#include "basic_string.h"
#include "basic_value.h"
unsigned char basic_string_target_parse(register basic* b,basic_string_target* t) {
    unsigned char variable,d[5]; unsigned int base,limit; int index;
    basic_spaces(b);
    if(!basic_letter(*b->cursor) || b->cursor[1]!='$') { b->error=BASIC_TYPE; return 0; }
    variable=(unsigned char)(basic_upper(*b->cursor)-'A'); b->cursor+=2;
    t->selector=variable; t->records=26+(unsigned int)variable*512;
    basic_spaces(b); if(*b->cursor!='(') return 1;
    ++b->cursor; index=basic_expression(b); basic_spaces(b);
    if(b->error) return 0;
    if(*b->cursor!=')') { b->error=BASIC_SYNTAX; return 0; } ++b->cursor;
    if(b->string_store==BASIC_NO_STORE) goto missing;
    if(!b->host.read(b,b->string_store,BASIC_STRING_DIRECTORY+(unsigned int)variable*5,(char*)d,5)) goto io;
    if(!d[0]) goto missing;
    base=(unsigned int)d[1]|((unsigned int)d[2]<<8);
    limit=(unsigned int)d[3]|((unsigned int)d[4]<<8);
    if(d[0]!=1 || base<BASIC_STRING_DATA || limit>(BASIC_STRING_BYTES-BASIC_STRING_DATA)/513-1 ||
       limit+1>(BASIC_STRING_BYTES-base)/513) goto io;
    if(index<0 || (unsigned int)index>limit) { b->error=BASIC_SUBSCRIPT; return 0; }
    t->selector=base+(unsigned int)index;
    t->records=base+limit+1+(unsigned int)index*512; return 1;
missing: b->error=BASIC_ARRAY; return 0;
io: b->error=BASIC_IO; return 0;
}