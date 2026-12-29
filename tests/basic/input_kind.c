/* The ordinary BASIC language fixture uses the full value module. This one
 * exercises the reduced production engine evaluator and its device dispatch. */
#include "../../src/apps/os/basic/basic_value.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static basic state;
#ifdef INPUT_KIND_Z80_TEST
volatile unsigned int input_kind_failure;
volatile unsigned char input_kind_finished;
void input_kind_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) {input_kind_failure=__LINE__;input_kind_stop();} } while(0)
#endif
static void kind(const char* text,unsigned char expected,unsigned int consumed) {
    state.cursor=text;
    assert(basic_input_kind(&state)==expected);
    assert(state.cursor==text+consumed);
}
static int device(unsigned char index) { assert(index<13);return index+10; }
static void evaluate(const char* text,int expected,unsigned char error) {
    int value;
    state.cursor=text;state.error=state.depth=0;
    value=basic_expression(&state);
    if(!error) assert(value==expected);
    assert(state.error==error);
    if(!error) assert(!*state.cursor);
}
static void run(void) {
    unsigned int byte;char text[2];
    kind("RND(10)",8,3); kind("RNDS",0,0);
    kind("STICK(1)",5,5);kind("strig(1)",6,5);kind("MoUsE(0)",7,5);
    kind(" \tSTICK",5,7);kind(" \tunknown",0,2);kind("",0,0);
    kind("STICKER",0,0);kind("STRIG1",0,0);kind("MOUSE$",0,0);
    kind("STICK_",5,5); /* Existing token boundary excludes only letters/digits/$. */
    for(byte=0;byte<256;++byte) {
        text[0]=(char)byte;text[1]=0;
        kind(text,0,(byte==' ' || byte=='\t')?1:0);
    }
    state.host.device=device;state.variables['I'-'A']=4;
    state.variables['S'-'A']=7;state.variables['M'-'A']=9;
    evaluate("I+3*2",10,0);evaluate("S+M",16,0);
    evaluate("-3+5",2,0);evaluate("",0,BASIC_SYNTAX);
    evaluate("stick(1)+STRIG(1)+Mouse(0)",42,0);
    evaluate("2*MOUSE(4)-STICK(4)",31,0);
    evaluate("STICK(0)",0,BASIC_RANGE);
    evaluate("MOUSE(5)",0,BASIC_RANGE);
}
#ifdef INPUT_KIND_Z80_TEST
void system_main(void) {run();input_kind_finished=1;input_kind_stop();}
#else
int main(void) {run();puts("PASS: engine device keyword boundaries, byte prefixes and numeric expressions");return 0;}
#endif
