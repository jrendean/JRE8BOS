#include "basic_value.h"

unsigned int BASIC_VALUE_CALL basic_line_number(basic *b) BASIC_VALUE_CALL_END
{
    unsigned int n=0; unsigned char d; basic_spaces(b);
    if(*b->cursor<'0' || *b->cursor>'9') { b->error=BASIC_SYNTAX; return 0; }
    do {
        d=(unsigned char)(*b->cursor++-'0');
        if(n>3276U || (n==3276U && d>7)) { b->error=BASIC_RANGE; return 0; }
        n=n*10+d;
    } while(*b->cursor>='0' && *b->cursor<='9');
    if(!n) b->error=BASIC_RANGE;
    return (unsigned int)n;
}
