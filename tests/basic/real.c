#include "../../src/apps/os/basic/basic.h"
#include "../../src/apps/os/basic/basic_real.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef BASIC_REAL_Z80_TEST
volatile unsigned int real_failure;
volatile unsigned char real_finished;
void real_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) {real_failure=__LINE__;real_stop();} } while(0)
#endif

static void calculate(basic_single left,char op,basic_single right,basic_single expected) {
    assert(basic_calculate(&left,right,op)==BASIC_OK);
#ifndef BASIC_REAL_Z80_TEST
    if(left!=expected) printf("operation %c right %08lX got %08lX expected %08lX\n",op,right,left,expected);
#endif
    assert(left==expected);
}
static void convert(basic_single value,int expected) {
    int out;
    assert(basic_to_int(value,&out)==BASIC_OK);
    assert(out==expected);
}
static void display(basic_single value,const char* text) {
    static char buf[150];
    unsigned char n;
    buf[148]=42; n=basic_real_format(value,buf); buf[n]=0;
#ifndef BASIC_REAL_Z80_TEST
    if(strcmp(buf,text)) printf("format %08lX expected [%s] got [%s]\n",value,text,buf);
#endif
    assert(!strcmp(buf,text) && buf[148]==42);
}
static void run(void) {
    basic_single v;
    int result=93;
    int i;
    display(0,"0"); display(0x82600000UL,"3.5");
    display(0x82E00000UL,"-3.5"); display(0x7F2AAAABUL,".3333333");
    display(0x80000000UL,".5"); display(0x7E000000UL,".125");
    display(basic_from_int(-32767-1),"-32768"); display(basic_from_int(100),"100");
    display(0xFF7FFFFFUL,"1.701412E+38");
    display(0x01000000UL,"2.938736E-39");
    assert(basic_order(0,0)==0);
    assert(basic_order(0x82400000UL,0x83000000UL)<0);
    assert(basic_order(0x82C00000UL,0x83800000UL)>0);
    assert(basic_order(0x817FFFFFUL,0x817FFFFEUL)>0);
    assert(basic_order(0x817FFFFEUL,0x817FFFFFUL)<0);
    assert(basic_order(0x80FFFFFFUL,0)<0);
    assert(basic_order(0x81000000UL,0x81800000UL)>0);
    assert(basic_order(0x8F7FFE00UL,0x8F7FFE00UL)==0);
    assert(basic_from_int(0)==0);
    assert(basic_from_int(1)==0x81000000UL);
    assert(basic_from_int(-32767-1)==0x90800000UL);
    for(i=-201;i<=201;++i) convert(basic_from_int(i),i);
    convert(basic_from_int(-32767-1),-32767-1);
    convert(basic_from_int(32767),32767);
    convert(0x80000000UL,0); convert(0x80000001UL,1);
    convert(0x81400000UL,2); convert(0x82200000UL,2);
    convert(0x82E00000UL,-4);
    convert(0x82A00000UL,-2);
    convert(0x82800000UL,-2);
    convert(0x90800000UL,-32767-1);
    assert(basic_to_int(0x90000000UL,&result)==BASIC_RANGE && result==93);
    calculate(basic_from_int(7),'/',basic_from_int(2),0x82600000UL);
    calculate(0x82600000UL,'*',basic_from_int(-2),basic_from_int(-7));
    calculate(0x81000000UL,'/',0x82400000UL,0x7F2AAAABUL);
    calculate(0x7F2AAAABUL,'*',0x82400000UL,0x81000000UL);
    calculate(0x81000000UL,'-',0x82600000UL,0x82A00000UL);
    calculate(0,'-',0x82600000UL,0x82E00000UL);
    calculate(0x82600000UL,'+',0x82E00000UL,0);
    calculate(0x81000000UL,'+',0x69000000UL,0x81000000UL);
    calculate(0x81000001UL,'+',0x69000000UL,0x81000002UL);
    calculate(0x81000000UL,'-',0x807FFFFFUL,0x69000000UL);
    calculate(0x01000000UL,'/',0x82000000UL,0);
    calculate(0xFF7FFFFFUL,'+',0x01000000UL,0xFF7FFFFFUL);
    calculate(basic_from_int(1),'/',basic_from_int(-4),0x7F800000UL);
    calculate(0x81000001UL,'*',0x81000001UL,0x81000002UL);
    calculate(0x81000001UL,'-',0x81000000UL,0x6A000000UL);
    calculate(0x807FFFFFUL,'+',0x68000000UL,0x81000000UL);
    v=0xFF7FFFFFUL;
    assert(basic_calculate(&v,0x82000000UL,'*')==BASIC_RANGE && v==0xFF7FFFFFUL);
    assert(basic_calculate(&v,0,'/')==BASIC_DIVZERO && v==0xFF7FFFFFUL);
}
#ifdef BASIC_REAL_Z80_TEST
void system_main(void) { run();real_finished=1;real_stop(); }
#else
int main(void) { run();puts("PASS: BASIC single-precision arithmetic, sign, conversion and range");return 0; }
#endif
