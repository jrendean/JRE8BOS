#include "basic_value.h"
unsigned char basic_arguments(basic* b,int* values,unsigned char maximum) {
    unsigned char count=0; basic_spaces(b);
    if(basic_boundary(b->cursor)) return 0;
    for(;;) {
        if(count==maximum) { b->error=BASIC_SYNTAX; return count; }
        values[count++]=basic_expression(b); basic_spaces(b);
        if(b->error || *b->cursor!=',') return count;
        ++b->cursor;
    }
}
