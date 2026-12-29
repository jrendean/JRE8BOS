#include "basic_value.h"

unsigned int BASIC_VALUE_CALL basic_line_number(basic *b) BASIC_VALUE_CALL_END
{
    unsigned int n; basic_spaces(b);
    if(*b->cursor<'0' || *b->cursor>'9') { b->error=BASIC_SYNTAX; return 0; }
    n=basic_decimal(b);
    if(!n || n>32767U) b->error=BASIC_RANGE;
    return (unsigned int)n;
}
