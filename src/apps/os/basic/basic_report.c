#include "basic.h"
static void output(basic* b,const char* text) { while(*text) b->host.putc(*text++); }
static void number(basic *b,int n)
{
    char digits[6]; unsigned int u,i=0;
    if(n<0) { b->host.putc('-'); u=(unsigned int)(-(n+1)); ++u; } else u=(unsigned int)n;
    do { digits[i++]=(char)('0'+u%10); u/=10; } while(u);
    while(i) b->host.putc(digits[--i]);
}
void basic_report(basic *b)
{
    static const char * const messages[]={"OK","Syntax error","Range/depth error","Program full",
        "Division by zero","Missing line","Break","File error","Unsupported",
        "FOR/NEXT error","RETURN without GOSUB","Control stack full","Out of DATA","Bad DATA",
        "Array not dimensioned","Subscript out of range","Array already dimensioned","Out of memory","Type mismatch","String too long","Frame timeout","WHILE/WEND error"};
    if(b->error) { output(b,"? "); output(b,messages[b->error]); if(b->line) { output(b," in "); number(b,(int)b->line); } b->host.putc('\n'); }
}
