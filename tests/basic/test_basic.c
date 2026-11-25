#include "basic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)) { printf("FAIL line %u: %s\n",(unsigned int)__LINE__,#c); exit(1); } } while(0)
static basic b;
static char output[2048],disk[512];
static unsigned int used,steps,led_index,led_on;
static void put(char c) { CHECK(used+1<sizeof output); output[used++]=c; output[used]=0; }
static unsigned char cancel(void) { return (unsigned char)(++steps>1000); }
static unsigned char load(const char *name,char *text,unsigned int size)
{ if(strcmp(name,"TEST.BAS") || strlen(disk)>=size) return 0; strcpy(text,disk); return 1; }
static unsigned char save(const char *name,const char *text,unsigned int size)
{ if(strcmp(name,"TEST.BAS") || size>=sizeof disk) return 0; memcpy(disk,text,size); disk[size]=0; return 1; }
static unsigned char led(unsigned int index,unsigned int on) { led_index=index; led_on=on; return 1; }
static const basic_host host={put,cancel,load,save,led};
static void submit(const char *s,unsigned char error)
{ unsigned char result; used=steps=0; output[0]=0; result=basic_submit(&b,s);
  if(result!=error) printf("Input: %s; result %u, expected %u\n",s,(unsigned int)result,(unsigned int)error);
  CHECK(result==error); }
int main(void)
{
    char before[512],line[80]; unsigned int i;
    basic_init(&b,&host);
    submit("pRiNt 2+3*4;(2+3)*4",0); CHECK(!strcmp(output,"1420\n"));
    submit("PRINT -32768;32767;(-7/2)",0); CHECK(!strcmp(output,"-3276832767-3\n"));
    submit("PRINT 32767+1",BASIC_RANGE); submit("PRINT -32768/-1",BASIC_RANGE);
    submit("PRINT 1/0",BASIC_DIVZERO); submit("PRINT (((((1)))))",BASIC_RANGE);
    submit("PRINT 1<2;1>=2;2<>3",0); CHECK(!strcmp(output,"-10-1\n"));
    submit("PRINT \"a:b\";:PRINT \"c\"",0); CHECK(!strcmp(output,"a:bc\n"));
    submit("AB=1",BASIC_SYNTAX); submit("PRINTX 1",BASIC_SYNTAX);
    submit("GOTO 10",BASIC_UNSUPPORTED);
    submit("30 PRINT A",0); submit("10 A=1",0); submit("20 A=A+2",0);
    submit("LIST",0); CHECK(!strcmp(output,"10 A=1\n20 A=A+2\n30 PRINT A\n"));
    submit("20 A=A+3",0); submit("RUN",0); CHECK(!strcmp(output,"4\n"));
    submit("20",0); submit("RUN",0); CHECK(!strcmp(output,"1\n"));
    submit("NEW",0); submit("10 A=A+1:PRINT A",0); submit("20 IF A<3 THEN 10",0);
    submit("30 END",0); submit("RUN",0); CHECK(!strcmp(output,"1\n2\n3\n"));
    submit("SAVE \"TEST.BAS\"",0); strcpy(before,b.program);
    submit("NEW",0); submit("LOAD \"TEST.BAS\"",0); CHECK(!strcmp(before,b.program));
    submit("LOAD \"MISSING.BAS\"",BASIC_IO); CHECK(!strcmp(before,b.program));
    strcpy(disk,"20 END\n10 PRINT 1\n"); submit("LOAD \"TEST.BAS\"",BASIC_SYNTAX); CHECK(!strcmp(before,b.program));
    strcpy(disk,"10 PRINT 7"); submit("LOAD \"TEST.BAS\"",0); submit("RUN",0); CHECK(!strcmp(output,"7\n"));
    submit("10 GOTO 99",0); submit("RUN",BASIC_MISSING_LINE); CHECK(b.line==10);
    basic_report(&b); CHECK(!strcmp(output,"? Missing line in 10\n"));
    submit("10 GOTO 10",0); submit("RUN",BASIC_BREAK);
    submit("LED 2,1",0); CHECK(led_index==2 && led_on==1);
    submit("LED 3,1",BASIC_RANGE); submit("LED 1,2",BASIC_RANGE);
    submit("NEW",0);
    for(i=1;i<=20;++i) {
        sprintf(line,"%u REM 012345678901234567890123456789",i);
        if(basic_submit(&b,line)==BASIC_FULL) break;
    }
    CHECK(i<20); strcpy(before,b.program); submit("32000 REM overflow is rejected",BASIC_FULL); CHECK(!strcmp(before,b.program));
    puts("PASS: BASIC expressions, bounds, editing, control flow, transactional load, save callback, LED and break");
    return 0;
}
