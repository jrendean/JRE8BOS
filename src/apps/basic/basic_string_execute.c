#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
static void io_number(basic *b,int n)
{
    char digits[6]; unsigned int u,i=0;
    if(n<0) { b->host.putc('-'); u=(unsigned int)(-(n+1)); ++u; } else u=(unsigned int)n;
    do { digits[i++]=(char)('0'+u%10); u/=10; } while(u);
    while(i) b->host.putc(digits[--i]);
}
static void print_statement(basic *b)
{
    unsigned char newline=1; basic_spaces(b);
    while(*b->cursor && *b->cursor!=':') {
        if(basic_string_value(b)==1) { basic_string_print(b); if(b->error) return; }
        else { int n=basic_expression(b); if(b->error) return; io_number(b,n); }
        basic_spaces(b); newline=1;
        if(*b->cursor!=',' && *b->cursor!=';') break;
        if(*b->cursor==',') b->host.putc(' ');
        ++b->cursor; basic_spaces(b); newline=0;
    }
    if(newline) b->host.putc('\n');
}
void basic_string_execute(basic* b) {
    unsigned char request=b->request; b->request=0;
    basic_input_cache_reset(b->cursor);
    if(request==BASIC_REQUEST_PRINT) print_statement(b);
    else if(request==BASIC_REQUEST_PREPARE) { basic_prepare(b); return; }

    else if(request==BASIC_REQUEST_ASSIGN) {
        const char* start;
        basic_spaces(b); start=b->cursor;
        if((basic_letter(*start) && start[1]=='$') || basic_word(b,"MID$")) {
            b->cursor=start; basic_string_assign(b);
        } else { b->request=BASIC_REQUEST_NUMASSIGN; return; }
    } else b->error=BASIC_UNSUPPORTED;
    basic_spaces(b);
    if(!b->error && *b->cursor && *b->cursor!=':') b->error=BASIC_SYNTAX;
}
