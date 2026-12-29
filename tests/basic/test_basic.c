#include "basic.h"
#include "basic_io.h"
#include "basic_value.h"
#if !defined(BASIC_INPUT_TESTS) && !defined(BASIC_FUNCTION_TESTS) && !defined(BASIC_FLOW_TESTS) && !defined(BASIC_STRING_TESTS) && !defined(BASIC_ARRAY_TESTS) && !defined(BASIC_COMPARE_TESTS) && !defined(BASIC_MUTATION_TESTS) && !defined(BASIC_STRARRAY_TESTS) && !defined(BASIC_DEVICE_TESTS) && !defined(BASIC_IF_TESTS)
#include "app_overlay_crc.h"
#define BASIC_CORE_TESTS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)) { printf("FAIL line %u: %s\n",(unsigned int)__LINE__,#c); exit(1); } } while(0)
static basic b;
#ifdef BASIC_INPUT_TESTS
/* Include the full Ctrl-U erase echo for a maximum-length input. */
static char output[1408];
#elif defined(BASIC_FLOW_TESTS)
static char output[240];
#elif defined(BASIC_FUNCTION_TESTS)
static char output[320];
#else
static char output[1024];
#endif
static char disk[BASIC_PROGRAM_BYTES+80],stores[3][BASIC_PROGRAM_BYTES];
#if defined(BASIC_CORE_TESTS) || defined(BASIC_WHILE_TESTS)
#define BASIC_NO_STRING_STORE
/* This fixture never allocates strings. Keep the monolithic simulator's
 * unused backing store out of its 64 KiB; allocation is asserted below. */
static char string_memory[1];
#else
static char string_memory[BASIC_STRING_BYTES];
#endif
static unsigned char allocated[4],fail_read,fail_write,fail_create;
static unsigned int used,steps,led_index,led_on,cancel_limit=1000,save_calls;
static void put(char c) { CHECK(used+1<sizeof output); output[used++]=c; output[used]=0; }
static unsigned char cancel(void) { return (unsigned char)(++steps>cancel_limit); }
static unsigned char create(const char* name,unsigned int capacity,unsigned char* id) {
    unsigned char i; CHECK(capacity==BASIC_PROGRAM_BYTES || capacity==BASIC_STRING_BYTES);
    if(fail_create && --fail_create==0) { *id=0; return 0; }
    if(!strcmp(name,"BASIC-ST")) {
#ifdef BASIC_NO_STRING_STORE
        CHECK(0); /* No string allocation is part of the core fixture. */
#endif
        CHECK(!allocated[3]); allocated[3]=1; *id=3; return 1;
    }
    for(i=0;i<3;++i) if(!allocated[i]) { allocated[i]=1; *id=i; return 1; }
    *id=0; return 0;
}
static void release(unsigned char id) { CHECK(id<4 && allocated[id]); allocated[id]=0; }
static unsigned char read_store(basic* state,unsigned char id,unsigned int at,char* dst,unsigned int n) {
    (void)state; CHECK(id<4 && allocated[id]); CHECK(at<=(id==3?BASIC_STRING_BYTES:BASIC_PROGRAM_BYTES) && n<=(id==3?BASIC_STRING_BYTES:BASIC_PROGRAM_BYTES)-at);
    if(fail_read) { fail_read=0; return 0; }
    memcpy(dst,(id==3?string_memory:stores[id])+at,n); return 1;
}
static unsigned char write_store(basic* state,unsigned char id,unsigned int at,const char* src,unsigned int n) {
    (void)state; CHECK(id<4 && allocated[id]); CHECK(at<=(id==3?BASIC_STRING_BYTES:BASIC_PROGRAM_BYTES) && n<=(id==3?BASIC_STRING_BYTES:BASIC_PROGRAM_BYTES)-at);
    if(fail_write && --fail_write==0) return 0;
    memcpy((id==3?string_memory:stores[id])+at,src,n); return 1;
}
static unsigned char load(basic* state,const char* name,unsigned char id,unsigned int* length) {
    unsigned int n=(unsigned int)strlen(disk); (void)state;
    if(strcmp(name,"TEST.BAS") || n>=BASIC_PROGRAM_BYTES) return 0;
    memcpy(stores[id],disk,n); *length=n; return 1;
}
static unsigned char save(const char* name,unsigned char id,unsigned int size) {
    ++save_calls;
    if(strcmp(name,"TEST.BAS") || size>=sizeof disk) return 0;
    memcpy(disk,stores[id],size); disk[size]=0; return 1;
}
#if !defined(BASIC_INPUT_TESTS) && !defined(BASIC_FUNCTION_TESTS) && !defined(BASIC_FLOW_TESTS) && !defined(BASIC_STRING_TESTS) && !defined(BASIC_ARRAY_TESTS) && !defined(BASIC_COMPARE_TESTS) && !defined(BASIC_MUTATION_TESTS) && !defined(BASIC_STRARRAY_TESTS) && !defined(BASIC_DEVICE_TESTS) && !defined(BASIC_IF_TESTS)
static const char* program(void) { stores[b.active][b.used]=0; return stores[b.active]; }
#endif
static unsigned char led(unsigned int index,unsigned int on) { led_index=index; led_on=on; return 1; }
static const char* keys;
static int key(void) {
#ifdef BASIC_DEVICE_TESTS
    if(!keys || !*keys) return -1;
#else
    CHECK(keys && *keys);
#endif
    return (unsigned char)*keys++;
}
static const basic_host host={put,cancel,load,save,led,create,release,read_store,write_store,key,0};
static void submit(const char *s,unsigned char error)
{ unsigned char result; used=steps=0; output[0]=0; result=basic_submit(&b,s);
  while(b.request && !b.error) { basic_io_execute(&b,read_store); if(!b.request || b.error) result=basic_resume(&b); }
  if(result!=error) printf("Input: %s; result %u, expected %u; line %u: %s\n",s,(unsigned int)result,(unsigned int)error,b.line,b.text);
  CHECK(result==error); }
#if defined(BASIC_INPUT_TESTS) || defined(BASIC_FUNCTION_TESTS) || defined(BASIC_FLOW_TESTS) || defined(BASIC_STRING_TESTS) || defined(BASIC_ARRAY_TESTS) || defined(BASIC_COMPARE_TESTS) || defined(BASIC_DEVICE_TESTS) || defined(BASIC_IF_TESTS)
static void flow_program(const char* text,unsigned char error,const char* expected) {
    strcpy(disk,text); submit("LOAD \"TEST.BAS\"",0); submit("RUN",error);
    CHECK(!strcmp(output,expected)); CHECK(!b.running && !b.for_count && !b.call_count);
}
#endif
#ifdef BASIC_IF_TESTS
int main(void) {
    basic_init(&b,&host);
    submit("IF 1 THEN PRINT 10 ELSE PRINT 20",0); CHECK(!strcmp(output,"10\n"));
    submit("IF 0 THEN PRINT 10 ELSE PRINT 20",0); CHECK(!strcmp(output,"20\n"));
    submit("IF 0 THEN PRINT 1/0:PRINT VAL(\"999999\")",0); CHECK(!used);
    submit("IF 1 THEN PRINT 3 ELSE PRINT 1/0:PRINT 9",0); CHECK(!strcmp(output,"3\n"));
    submit("IF 0 THEN IF 1 THEN PRINT 1 ELSE PRINT 2 ELSE PRINT 3",0); CHECK(!strcmp(output,"3\n"));
    submit("IF 1 THEN IF 0 THEN PRINT 1 ELSE PRINT 2 ELSE PRINT 3",0); CHECK(!strcmp(output,"2\n"));
    submit("IF 1 THEN IF 1 THEN PRINT 1 ELSE PRINT 2 ELSE PRINT 3",0); CHECK(!strcmp(output,"1\n"));
    submit("IF LEN(\"a\") THEN A$=\"ELSE:THEN\":PRINT A$ ELSE PRINT 1/0",0); CHECK(!strcmp(output,"ELSE:THEN\n"));
    submit("IF 0 THEN REM ELSE PRINT 9",0); CHECK(!used);
    submit("IF 1 THEN PRINT \"YES\"; ELSE PRINT \"NO\"",0); CHECK(!strcmp(output,"YES"));
    submit("IF 1 THEN",BASIC_SYNTAX); submit("IF 0 THEN 9 ELSE",BASIC_SYNTAX);
    submit("IF 1 PRINT 2",BASIC_SYNTAX); submit("ELSE PRINT 3",BASIC_SYNTAX);
    flow_program("10 IF 0 THEN 30 ELSE 20\n20 PRINT 7:END\n30 PRINT 9\n",0,"7\n");
    flow_program("10 IF 1 THEN GOSUB 100 ELSE PRINT 99\n20 PRINT 8:END\n100 PRINT 7:RETURN\n",0,"7\n8\n");
    flow_program("10 FOR I=1 TO 2:IF I=1 THEN PRINT I ELSE PRINT I+10\n20 NEXT I\n",0,"1\n12\n");
    flow_program("10 IF 0 THEN PRINT 1 ELSE A=3:PRINT A\n",0,"3\n");
    flow_program("10 ELSE PRINT 3\n",BASIC_SYNTAX,"");
    flow_program("10 FOR I=2 TO 1:IF 1 THEN FOR J=1 TO 2\n20 NEXT J:NEXT I:PRINT 7\n",0,"7\n");
    flow_program("10 FOR I=2 TO 1:IF 0 THEN NEXT I ELSE PRINT 99\n20 PRINT 7\n",0,"7\n");
    flow_program("10 IF 0 THEN DATA 1 ELSE DATA 2\n20 READ A,B:PRINT A;B\n",0,"12\n");
    basic_destroy(&b); puts("PASS: BASIC inline/nested IF/THEN/ELSE, skipped effects and control flow"); return 0;
}
#endif
#ifdef BASIC_ARRAY_TESTS
static void array_tests(void) {
    char command[80]; unsigned int maximum=BASIC_ARRAY_BYTES/2-2;
    static const unsigned char lows[]={0,1,127,128,255};
    unsigned int high,low; basic_target target; int expected;
    submit("NEW",0);
    submit("PRINT A(0)",BASIC_ARRAY); submit("A(0)=3",BASIC_ARRAY);
    submit("DIM A(2)",0); submit("PRINT A(0);A(1);A(2)",0); CHECK(!strcmp(output,"000\n"));
    target.variable=0; target.offset=b.arrays[0]+1;
    /* Exercise every high byte and low-byte boundaries through the real
     * bank-value decoder, including native hosts whose int is wider. */
    for(high=0;high<256;++high) for(low=0;low<sizeof lows;++low) {
        stores[b.array_store][target.offset]=(char)lows[low];
        stores[b.array_store][target.offset+1]=(char)high;
        expected=(high<128?(int)high:(int)high-256)*256+lows[low];
        CHECK(basic_value_get(&b,&target)==expected);
    }
    submit("A=9:A(0)=-32768:A(2)=32767:PRINT A;A(0);A(2)",0);
    CHECK(!strcmp(output,"9-3276832767\n"));
    submit("DIM A(3)",BASIC_REDIM); submit("PRINT A(0)",0); CHECK(!strcmp(output,"-32768\n"));
    submit("A(-1)=2",BASIC_SUBSCRIPT); submit("PRINT A(3)",BASIC_SUBSCRIPT);
    submit("PRINT A(32767+1)",BASIC_RANGE); submit("PRINT A(1,2)",BASIC_SYNTAX);
    submit("DIM B(-1)",BASIC_SUBSCRIPT); submit("DIM BB(2)",BASIC_SYNTAX);
    submit("DIM M(1,2)",0);
    submit("M(1,2)=37:M(0,0)=-5:PRINT M(0,0);M(0,1);M(1,2)",0);
    CHECK(!strcmp(output,"-5037\n"));
    submit("M(0,3)=2",BASIC_SUBSCRIPT); submit("PRINT M(2,0)",BASIC_SUBSCRIPT);
    submit("PRINT M(1)",BASIC_SUBSCRIPT); submit("PRINT M(0,-1)",BASIC_SUBSCRIPT);
    submit("DIM N(1,-1)",BASIC_SUBSCRIPT); submit("DIM B",BASIC_SYNTAX);
    submit("DIM B(2),C(B(0)+2)",0);
    submit("A(1)=2:B(A(1))=17:C(1)=B(2)+3:PRINT C(1)",0); CHECK(!strcmp(output,"20\n"));
    keys="bad\r42\r"; submit("I=1:INPUT A(I+1):PRINT A(2)",0); CHECK(strstr(output,"42\n"));
    keys="\003"; submit("INPUT A(2)",BASIC_BREAK); submit("PRINT A(2)",0); CHECK(!strcmp(output,"42\n"));
    fail_read=1; submit("A(1)=9",BASIC_IO); fail_write=1; submit("A(1)=9",BASIC_IO);
    submit("PRINT A(1)",0); CHECK(!strcmp(output,"2\n"));
    submit("30 REM EDIT",0); submit("SAVE \"TEST.BAS\"",0); submit("PRINT A(2)",0); CHECK(!strcmp(output,"42\n"));
    submit("LOAD \"MISSING.BAS\"",BASIC_IO); submit("PRINT A(2)",0); CHECK(!strcmp(output,"42\n"));
    submit("LOAD \"TEST.BAS\"",0); CHECK(b.array_store==BASIC_NO_STORE && !allocated[2]);
    submit("DIM A(0)",0); submit("NEW",0); CHECK(b.array_store==BASIC_NO_STORE && !allocated[2]);
    fail_create=1; submit("DIM A(1)",BASIC_MEMORY); CHECK(b.array_store==BASIC_NO_STORE && !allocated[2]);
    fail_write=1; submit("DIM A(1)",BASIC_IO); CHECK(!b.arrays[0] && b.array_store==BASIC_NO_STORE && !allocated[2]);
    cancel_limit=2; submit("DIM A(175)",BASIC_BREAK); cancel_limit=1000;
    CHECK(!b.arrays[0] && b.array_store==BASIC_NO_STORE && !allocated[2]);
    submit("DIM A(0):A(0)=8",0); fail_write=1; submit("DIM B(1)",BASIC_IO);
    CHECK(!b.arrays[1]); submit("PRINT A(0)",0); CHECK(!strcmp(output,"8\n"));
    submit("NEW",0); sprintf(command,"DIM A(%u)",maximum); submit(command,0);
    sprintf(command,"A(%u)=-123:PRINT A(%u)",maximum,maximum); submit(command,0); CHECK(!strcmp(output,"-123\n"));
    submit("DIM B(0)",BASIC_MEMORY); submit("NEW",0);
    sprintf(command,"DIM A(%u)",maximum+1); submit(command,BASIC_MEMORY); CHECK(!allocated[2]);
    flow_program("10 DIM A(2):I=0:READ I,A(I):PRINT I;A(0);A(1):END\n20 DATA 1,7\n",0,"170\n");
    flow_program("10 DIM A(2):FOR I=0 TO 2:READ A(I):NEXT I\n20 PRINT A(0)+A(1)+A(2):END\n30 DATA 2,3,4\n",0,"9\n");
    flow_program("10 DIM A(1):PRINT A(0)\n",0,"0\n"); submit("A(0)=9",0);
    submit("RUN",0); CHECK(!strcmp(output,"0\n")); submit("NEW",0);
}
#endif
#if defined(BASIC_STRING_TESTS)
static void string_tests(void) {
    char saved[260]; unsigned int i;
    submit("NEW",0);
    submit("PRINT A$;Z$",0); CHECK(!strcmp(output,"\n") && b.string_store==BASIC_NO_STORE);
    submit("A$=\"\"",0); CHECK(b.string_store==BASIC_NO_STORE);
    submit("a$=\"Hello\":LET B$=A$+\" world\":PRINT B$",0); CHECK(!strcmp(output,"Hello world\n"));
    submit("A=7:DIM A(0):A(0)=8:PRINT A;A(0);A$",0); CHECK(!strcmp(output,"78Hello\n"));
    submit("Z$=(A$+(\"!\")):PRINT Z$;\":\";B$,A",0); CHECK(!strcmp(output,"Hello!:Hello world 7\n"));
    submit("A$=A$+A$:PRINT A$",0); CHECK(!strcmp(output,"HelloHello\n"));
    submit("B$=\"x:y\":PRINT B$;:PRINT \"!\"+\"?\"",0); CHECK(!strcmp(output,"x:y!?\n"));
    submit("PRINT (\"a\"+\"b\"),2*(3+4)",0); CHECK(!strcmp(output,"ab 14\n"));
    submit("PRINT Z$;",0); CHECK(!strcmp(output,"Hello!"));
    submit("A$=12",BASIC_TYPE); submit("A=\"abc\"",BASIC_TYPE); submit("A=A$",BASIC_TYPE);
    submit("A$=\"x\"+1",BASIC_TYPE); submit("A$=A$+A",BASIC_TYPE);
    submit("A$=\"bad",BASIC_SYNTAX); submit("A$=(\"x\"",BASIC_SYNTAX);
    submit("A$=\"x\" trailing",BASIC_SYNTAX); submit("A$=((((\"x\"))))",BASIC_RANGE);
    submit("A$(0)=\"x\"",BASIC_ARRAY);
    submit("READ A$",BASIC_OUT_DATA);
    submit("PRINT A$",0); CHECK(!strcmp(output,"HelloHello\n"));
    submit("C$=\"abcdefghijklmnop\"",0);
    for(i=0;i<3;++i) submit("C$=C$+C$",0);
    submit("C$=C$+C$",BASIC_STRING_LONG); submit("PRINT C$",0); CHECK(strlen(output)==129);
    submit("D$=C$+C$",BASIC_STRING_LONG);
    submit("D$=C$+C$",BASIC_STRING_LONG);
    submit("E$=C$+\"abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz\"",0);
    submit("E$=E$+\"abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz\"",0);
    submit("E$=E$+\"abcdefghijklmnopqrstuvw\"",0);
    submit("PRINT E$",0); CHECK(strlen(output)==256); strcpy(saved,output);
    submit("E$=E$+\"x\"",BASIC_STRING_LONG); submit("PRINT E$",0); CHECK(!strcmp(output,saved));
    for(i=0;i<40;++i) { submit("Z$=\"reuse\":Z$=Z$+\"!\"",0); }
    submit("PRINT Z$",0); CHECK(!strcmp(output,"reuse!\n"));
    for(i=1;i<=3;++i) { fail_write=(unsigned char)i; submit("A$=\"replacement\"",BASIC_IO); submit("PRINT A$",0); CHECK(!strcmp(output,"HelloHello\n")); }
    fail_read=1; submit("PRINT A$",BASIC_IO);
    submit("30 REM EDIT",0); submit("SAVE \"TEST.BAS\"",0); submit("LOAD \"MISSING.BAS\"",BASIC_IO);
    submit("PRINT A$",0); CHECK(!strcmp(output,"HelloHello\n"));
    submit("LOAD \"TEST.BAS\"",0); CHECK(b.string_store==BASIC_NO_STORE && !allocated[3]);
    fail_create=1; submit("A$=\"x\"",BASIC_MEMORY); CHECK(!allocated[3]);
    fail_write=1; submit("A$=\"x\"",BASIC_IO); CHECK(!allocated[3] && b.string_store==BASIC_NO_STORE);
    cancel_limit=1; submit("A$=\"x\"",BASIC_BREAK); cancel_limit=1000; CHECK(!allocated[3]);
    flow_program("10 A$=A$+\"hello\":FOR I=1 TO 2:GOSUB 100:NEXT I\n20 PRINT A$:END\n100 A$=A$+\"!\":RETURN\n",0,"hello!!\n");
    submit("RUN",0); CHECK(!strcmp(output,"hello!!\n"));
    submit("A$=\"retained\":STOP",0); submit("PRINT A$",0); CHECK(!strcmp(output,"retained\n"));
    submit("NEW",0); CHECK(!allocated[3]);
    submit("A$=\"cleanup\"",0); basic_destroy(&b); CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]); basic_init(&b,&host);
}
#endif
#ifdef BASIC_ARRAY_TESTS
int main(void) {
    basic_init(&b,&host); array_tests(); basic_destroy(&b);
    puts("PASS: BASIC numeric arrays"); return 0;
}
#endif
#ifdef BASIC_STRING_TESTS
int main(void) {
    basic_init(&b,&host); string_tests(); basic_destroy(&b);
    puts("PASS: BASIC string storage and expressions"); return 0;
}
#endif
#ifdef BASIC_FLOW_TESTS
#ifndef BASIC_FLOW_IO_TESTS
static void flow_tests(void) {
#ifdef BASIC_WHILE_TESTS
    submit("DIM A(2)",0);
    submit("P=1:A(1)=2:A(2)=7:SWAP P,A(P)",0);
    submit("? P;A(1);A(2)",0); CHECK(!strcmp(output,"217\n"));
    submit("SWAP A(1),A(2):SWAP P,P",0);
    submit("? P;A(1);A(2)",0); CHECK(!strcmp(output,"271\n"));
    submit("SWAP P,A(3)",BASIC_SUBSCRIPT); submit("SWAP P,A(1) X",BASIC_SYNTAX);
    submit("? P;A(1)",0); CHECK(!strcmp(output,"27\n"));
    submit("NEW",0);
    submit("WHILE 1",BASIC_UNSUPPORTED); submit("WEND",BASIC_UNSUPPORTED);
    flow_program("10 A=1:WHILE A<4:PRINT A;:A=A+1:WEND:PRINT A\n",0,"1234\n");
    flow_program("10 WHILE 0:PRINT \"WEND\":WHILE X:WEND\n20 REM WEND\n30 WEND:PRINT 9\n",0,"9\n");
    flow_program("10 WHILE A<2:FOR I=1 TO 2:PRINT I;:NEXT:A=A+1:WEND:PRINT A\n",0,"12122\n");
    flow_program("10 FOR I=1 TO 2:A=0:WHILE A<I:A=A+1:WEND:PRINT A;:NEXT:END\n",0,"12");
    flow_program("10 WEND\n",BASIC_WHILE_ERROR,"");
    flow_program("10 WHILE 0\n20 PRINT 5\n",BASIC_WHILE_ERROR,"");
    flow_program("10 WHILE 1:NEXT\n",BASIC_LOOP,"");
    flow_program("10 WHILE 1:GOSUB 30:END\n30 WEND\n",BASIC_WHILE_ERROR,"");
    flow_program("10 ON 1+1 GOTO 99,30,40\n20 END\n30 PRINT 7:END\n40 PRINT 8\n",0,"7\n");
    flow_program("10 ON 0 GOTO 999:ON 3 GOSUB 111,333:PRINT 4\n",0,"4\n");
    flow_program("10 ON 1 GOSUB 100,200:PRINT 4:END\n100 PRINT 2;:RETURN\n200 END\n",0,"24\n");
    flow_program("10 ON -1 GOTO 20\n",BASIC_RANGE,"");
    flow_program("10 ON 256 GOSUB 20\n",BASIC_RANGE,"");
    flow_program("10 ON 1 GOTO 20,:PRINT 3\n20 END\n",BASIC_SYNTAX,"");
    flow_program("10 ON 2 GOTO 20,123\n20 END\n",BASIC_MISSING_LINE,"");
    flow_program("10 WHILE 1:GOSUB 30:END\n30 WHILE 1:RETURN\n",0,"");
    flow_program("10 WHILE 1:WEND\n",BASIC_BREAK,"");
    flow_program("10 ON 1 GOSUB 100:END\n20 PRINT 7:END\n100 RETURN 20\n",0,"7\n");
#else
    submit("FOR I=1 TO 3",BASIC_UNSUPPORTED); submit("NEXT",BASIC_UNSUPPORTED);
    submit("GOSUB 10",BASIC_UNSUPPORTED); submit("RETURN",BASIC_UNSUPPORTED);
    submit("GOSUB 0",BASIC_RANGE); submit("GOSUB 32768",BASIC_RANGE);
    submit("GOSUB 999999999999999",BASIC_RANGE); submit("GOSUB -1",BASIC_SYNTAX);
    submit("GOSUB +1",BASIC_SYNTAX); submit("GOSUB A",BASIC_SYNTAX);
    flow_program("10 GOSUB 32767:END\n32767 PRINT 8:RETURN\n",0,"8\n");
    submit("GOSUB 0",BASIC_RANGE); submit("GOSUB 32768",BASIC_RANGE);
    submit("GOSUB 999999999999999",BASIC_RANGE); submit("GOSUB -1",BASIC_SYNTAX);
    submit("GOSUB +1",BASIC_SYNTAX); submit("GOSUB A",BASIC_SYNTAX);
    flow_program("10 GOSUB 32767:END\n32767 PRINT 8:RETURN\n",0,"8\n");
    flow_program("10 FOR I=1 TO 3:PRINT I;:NEXT I:PRINT I\n",0,"1234\n");
    flow_program("10 FOR I=3 TO 1 STEP -1:PRINT I;:NEXT:PRINT I\n",0,"3210\n");
    flow_program("10 FOR I=2 TO 2 STEP 2:PRINT I;:NEXT:PRINT I\n",0,"24\n");
    flow_program("10 A=3:S=1:FOR I=1 TO A STEP S\n20 A=0:S=0:PRINT I;:NEXT:PRINT I\n",0,"1234\n");
    flow_program("10 FOR I=2 TO 1:PRINT \"NEXT:I\":FOR J=1 TO 3\n20 REM NEXT I:FOR X=1 TO 3\n30 NEXT J:NEXT I:PRINT I\n",0,"2\n");
    flow_program("10 FOR I=1 TO 2:FOR J=2 TO 1:PRINT 1/0:NEXT J\n20 PRINT I;:NEXT I:PRINT 0\n",0,"120\n");
    flow_program("10 A=0:FOR I=1 TO 2:FOR J=1 TO 3:A=A+1:NEXT J:NEXT I\n20 PRINT A\n",0,"6\n");
    flow_program("10 A=0:GOSUB 100:PRINT A:GOSUB 100:PRINT A:END\n100 A=A+1:GOSUB 200:RETURN\n200 A=A+1:RETURN\n",0,"2\n4\n");
    flow_program("10 FOR I=1 TO 2:GOSUB 100:NEXT I:PRINT 9:END\n100 FOR J=1 TO 3:PRINT I;:RETURN\n",0,"129\n");
    flow_program("10 GOSUB 100\n20 PRINT 7:END\n100 RETURN\n",0,"7\n");
    flow_program("10 GOSUB 100:   \n20 PRINT 7:END\n100 RETURN\n",0,"7\n");
    flow_program("10 FOR I=1 TO 2:\n20 PRINT I;:NEXT I:PRINT 0\n",0,"120\n");
    flow_program("10 RETURN\n",BASIC_RETURN,""); CHECK(b.line==10);
    flow_program("10 NEXT I\n",BASIC_LOOP,"");
    flow_program("10 FOR I=1 TO 2:NEXT J\n",BASIC_LOOP,"");
    flow_program("10 FOR I=1 TO 2:FOR I=1 TO 2\n",BASIC_LOOP,"");
    flow_program("10 FOR I=2 TO 1:PRINT 0\n",BASIC_LOOP,"");
    flow_program("10 FOR I=1 TO 2 STEP 0:NEXT I\n",BASIC_RANGE,"");
    flow_program("10 FOR I=32767 TO 32767:NEXT I\n",BASIC_RANGE,"");
    flow_program("10 FOR I=-32768 TO -32768 STEP -1:NEXT I\n",BASIC_RANGE,"");
    flow_program("10 GOSUB 999\n",BASIC_MISSING_LINE,""); CHECK(b.line==10);
    flow_program("10 GOSUB 10\n",BASIC_STACK,"");
    flow_program("10 A=0:GOSUB 100:PRINT A:END\n100 A=A+1:IF A=8 THEN 200\n110 GOSUB 100\n200 RETURN\n",0,"8\n");
    flow_program("10 FOR A=1 TO 1:FOR B=1 TO 1:FOR C=1 TO 1:FOR D=1 TO 1\n20 FOR E=1 TO 1:FOR F=1 TO 1:FOR G=1 TO 1:FOR H=1 TO 1\n30 PRINT 7\n40 NEXT H:NEXT G:NEXT F:NEXT E\n50 NEXT D:NEXT C:NEXT B:NEXT A\n",0,"7\n");
    flow_program("10 A=0:GOSUB 100:PRINT A:END\n100 A=A+1:IF A=8 THEN 200\n110 GOSUB 100\n200 RETURN\n",0,"8\n");
    flow_program("10 FOR A=1 TO 1:FOR B=1 TO 1:FOR C=1 TO 1:FOR D=1 TO 1\n20 FOR E=1 TO 1:FOR F=1 TO 1:FOR G=1 TO 1:FOR H=1 TO 1\n30 PRINT 7\n40 NEXT H:NEXT G:NEXT F:NEXT E\n50 NEXT D:NEXT C:NEXT B:NEXT A\n",0,"7\n");
    flow_program("10 FOR A=1 TO 1:FOR B=1 TO 1:FOR C=1 TO 1:FOR D=1 TO 1\n20 FOR E=1 TO 1:FOR F=1 TO 1:FOR G=1 TO 1:FOR H=1 TO 1\n30 FOR I=1 TO 1\n",BASIC_STACK,"");
    flow_program("10 FOR I=1 TO 2:GOSUB 100:NEXT I:END\n100 NEXT I:RETURN\n",BASIC_LOOP,"");
    flow_program("10 FOR I=1 TO 3 STEP 1/0:NEXT I\n",BASIC_DIVZERO,"");
    flow_program("10 GOSUB 100 X\n100 RETURN\n",BASIC_SYNTAX,"");
    flow_program("10 FOR I=1 TO 2:NEXT I,J\n",BASIC_SYNTAX,"");
    flow_program("10 FOR I=1 TO 2:GOTO 10\n",BASIC_LOOP,"");
    flow_program("10 FOR I=1 TO 2:STOP:NEXT I\n",0,"");
    flow_program("10 FOR I=1 TO 2:GOTO 20\n20 GOTO 20\n",BASIC_BREAK,"");
#endif
    submit("NEW",0);
}
#else
static void io_tests(void) {
#ifdef BASIC_DATA_TESTS
    unsigned char fault;
    flow_program("10 READ A$,B,C$:PRINT A$;B;C$:RESTORE:READ D$:PRINT D$:END\n20 DATA \"Hi\",-2,\"!\"\n",0,"Hi-2!\nHi\n");
    flow_program("10 READ A$,B$,C$:PRINT LEN(A$);B$;C$:END\n20 DATA \"\",\" x,y:THEN ELSE \",\"42\"\n",0,"0 x,y:THEN ELSE 42\n");
    flow_program("10 DIM B$(0),C(1):I=0:READ I,B$(I),C(I)\n20 PRINT I;B$(0);C(0);C(1):END\n30 DATA 1,\"array\",7\n",0,"1array70\n");
    flow_program("10 DIM B$(0):READ B$(LEN(\"x\")-1):PRINT B$(0):END\n20 DATA \"index\"\n",0,"index\n");
    flow_program("10 IF 0 THEN DATA \"THEN:ELSE\" ELSE DATA \"second\"\n20 READ A$,B$:PRINT A$;B$:END\n",0,"THEN:ELSEsecond\n");
    flow_program("10 READ A$,A$:PRINT A$:RESTORE 30:READ B$:PRINT B$:END\n20 DATA \"first\",\"last\"\n30 REM skipped\n40 DATA \"restored\"\n",0,"last\nrestored\n");
    flow_program("10 A$=\"old\":READ A$\n20 DATA 12\n",BASIC_TYPE,"");
    submit("PRINT A$",0); CHECK(!strcmp(output,"old\n"));
    submit("READ A",0); CHECK(b.variables[0]==12);
    flow_program("10 READ A$,B\n20 DATA \"kept\",\"next\"\n",BASIC_TYPE,"");
    submit("PRINT A$",0); CHECK(!strcmp(output,"kept\n"));
    submit("READ B$:PRINT B$",0); CHECK(!strcmp(output,"next\n"));
    flow_program("10 READ A$,B$(0)\n20 DATA \"untouched\"\n",BASIC_ARRAY,"");
    submit("READ A$:PRINT A$",0); CHECK(!strcmp(output,"untouched\n"));
    flow_program("10 DIM A$(0):READ B$,A$(1)\n20 DATA \"untouched\"\n",BASIC_SUBSCRIPT,"");
    submit("READ B$:PRINT B$",0); CHECK(!strcmp(output,"untouched\n"));
    flow_program("10 READ A$,BB$\n20 DATA \"untouched\"\n",BASIC_SYNTAX,"");
    submit("READ A$:PRINT A$",0); CHECK(!strcmp(output,"untouched\n"));
    flow_program("10 READ A$\n20 DATA \"unterminated\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A$\n20 DATA \"x\"+\"y\"\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A$,B$\n20 DATA \"x\",\n",BASIC_BAD_DATA,"");
    submit("PRINT A$",0); CHECK(!strcmp(output,"x\n"));
    flow_program("10 READ A$,B$\n20 DATA \"x\"\n",BASIC_OUT_DATA,"");
    submit("PRINT A$",0); CHECK(!strcmp(output,"x\n"));
    for(fault=1;fault<=3;++fault) {
        flow_program("10 END\n20 DATA \"replacement\",7\n",0,"");
        submit("A$=\"old\"",0); fail_write=fault; submit("READ A$",BASIC_IO);
        submit("PRINT A$",0); CHECK(!strcmp(output,"old\n"));
        submit("READ B",0); CHECK(b.variables[1]==7);
    }
    flow_program("10 END\n20 DATA \"new\",8\n",0,"");
    fail_create=1; submit("READ A$",BASIC_MEMORY); CHECK(b.string_store==BASIC_NO_STORE);
    submit("READ B",0); CHECK(b.variables[1]==8);
    submit("RESTORE",0); fail_read=1; submit("READ A$",BASIC_IO);
    submit("READ A$:PRINT A$",0); CHECK(!strcmp(output,"new\n"));
    submit("RESTORE",0); cancel_limit=0; submit("READ A$",BASIC_BREAK); cancel_limit=1000;
    submit("READ A$:PRINT A$",0); CHECK(!strcmp(output,"new\n"));
#else
    char long_input[90]; unsigned int i;
    keys="42\r"; submit("INPUT A",0); CHECK(b.variables[0]==42 && !strcmp(output,"? 42\n"));
    keys="bad\r32768\r-32768\r"; submit("INPUT \"AGE\";A",0);
    CHECK(b.variables[0]==-32768L && strstr(output,"? Redo from start\n") && strstr(output,"AGE? -32768\n"));
    keys="12\b3\r"; submit("INPUT A",0); CHECK(b.variables[0]==13);
    keys="99\025-7\r"; submit("INPUT A",0); CHECK(b.variables[0]==-7);
    keys="\003"; submit("INPUT A",BASIC_BREAK); CHECK(b.variables[0]==-7);
    keys="\r1+2\r+ 1\r +12 \t\r"; submit("INPUT A",0); CHECK(b.variables[0]==12);
    for(i=0;i<80;++i) long_input[i]='0'; strcpy(long_input+80,"\r4\r");
    keys=long_input; submit("INPUT A",0); CHECK(b.variables[0]==4 && strstr(output,"Redo from start"));
    keys="7\r"; submit("INPUT A:PRINT A*2",0); CHECK(!strcmp(output,"? 7\n14\n"));
    keys=""; submit("INPUT A,B",BASIC_SYNTAX); submit("INPUT \"X\",A",BASIC_SYNTAX);
    submit("INPUT AA",BASIC_SYNTAX);
    keys="3\r\n4\n";
    flow_program("10 A=0:FOR I=1 TO 2:GOSUB 100:NEXT I:PRINT A:END\n100 INPUT B:A=A+B:RETURN\n",0,"? 3\n? 4\n7\n");
    keys="\003"; flow_program("10 FOR I=1 TO 2:INPUT A:NEXT I\n",BASIC_BREAK,"? \n"); CHECK(b.line==10);
    flow_program("10 READ A,B:PRINT A;B:RESTORE:READ C:PRINT C:END\n20 DATA 1,-2\n",0,"1-2\n1\n");
    flow_program("10 READ A,B,C:PRINT A;B;C:END\n20 PRINT \"DATA 90\":DATA +1:REM DATA 88\n30 DATA 2, 3\n",0,"123\n");
    flow_program("10 RESTORE 30:READ A:PRINT A:END\n20 DATA 1\n30 REM NO DATA\n40 DATA 9\n",0,"9\n");
    flow_program("10 READ A:RESTORE 999\n20 DATA 1,2\n",BASIC_MISSING_LINE,"");
    submit("READ B",0); CHECK(b.variables[1]==2);
    submit("READ B",BASIC_OUT_DATA);
    submit("RESTORE 0",BASIC_RANGE); submit("RESTORE 32768",BASIC_RANGE); submit("RESTORE A",BASIC_SYNTAX);
    submit("RESTORE +1",BASIC_SYNTAX); submit("RESTORE -1",BASIC_SYNTAX);
    submit("RESTORE 999999999999999",BASIC_RANGE);
    submit("RESTORE +1",BASIC_SYNTAX); submit("RESTORE -1",BASIC_SYNTAX);
    submit("RESTORE 999999999999999",BASIC_RANGE);
    flow_program("10 READ A,B\n20 DATA 5\n",BASIC_OUT_DATA,""); CHECK(b.variables[0]==5);
    flow_program("10 READ A\n20 DATA 32768\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A\n20 DATA 1+2\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A\n20 DATA \"TEXT\"\n",BASIC_TYPE,"");
    submit("READ A$:PRINT A$",0); CHECK(!strcmp(output,"TEXT\n"));
    flow_program("10 READ A\n20 DATA\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A,B\n20 DATA 1,\n",BASIC_BAD_DATA,""); CHECK(b.variables[0]==1);
    flow_program("10 READ A\n",BASIC_OUT_DATA,"");
    flow_program("10 DATA -32768,32767:READ A,B:PRINT A;B\n",0,"-3276832767\n");
    flow_program("10 READ A:PRINT A\n20 DATA 9,8\n",0,"9\n");
    submit("READ B",0); CHECK(b.variables[1]==8);
    submit("RESTORE",0); submit("READ A,AB",BASIC_SYNTAX); submit("READ B",0); CHECK(b.variables[1]==9);
    submit("SAVE \"TEST.BAS\"",0); submit("READ B",0); CHECK(b.variables[1]==8);
    submit("30 REM EDIT",0); submit("READ B",0); CHECK(b.variables[1]==9);
    submit("LOAD \"TEST.BAS\"",0); submit("READ B",0); CHECK(b.variables[1]==9);
    submit("NEW",0); submit("READ B",BASIC_OUT_DATA); submit("RESTORE",0);
#endif
}
#endif
int main(void) {
    basic_init(&b,&host);
#ifdef BASIC_FLOW_IO_TESTS
    io_tests();
#else
    flow_tests();
#endif
    basic_destroy(&b);
    CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]);
#ifdef BASIC_DATA_TESTS
    puts("PASS: BASIC mixed string/numeric DATA, arrays, RESTORE and failures");
#else
    puts("PASS: BASIC control flow, numeric INPUT and DATA/READ/RESTORE");
#endif
    return 0;
}
#endif
#ifdef BASIC_INPUT_TESTS
static void string_input_tests(void) {
    static char text[270]; unsigned int i; const char* untouched="unused";
    submit("NEW",0);
    keys="\r"; submit("INPUT A$",0); CHECK(!strcmp(output,"? \n") && !allocated[3]);
    keys="  Hello, \"World\": +1  \r"; submit("INPUT \"NAME\";A$",0);
    submit("PRINT A$",0); CHECK(!strcmp(output,"  Hello, \"World\": +1  \n"));
    keys="ab\bC\177D\t!\r"; submit("INPUT A$",0); submit("PRINT A$",0); CHECK(!strcmp(output,"aD\t!\n"));
    keys="discard\025kept\r"; submit("INPUT A$",0); submit("PRINT A$",0); CHECK(!strcmp(output,"kept\n"));
    keys="changed\003"; submit("INPUT A$",BASIC_BREAK); submit("PRINT A$",0); CHECK(!strcmp(output,"kept\n"));
    keys=untouched; submit("INPUT A$,B$",BASIC_SYNTAX); CHECK(keys==untouched);
    submit("INPUT A$(0)",BASIC_ARRAY); CHECK(keys==untouched);
    submit("INPUT \"X\",A$",BASIC_SYNTAX); CHECK(keys==untouched);
    b.host.key=0; submit("INPUT A$",BASIC_UNSUPPORTED); b.host.key=key;
    for(i=0;i<255;++i) text[i]='x'; strcpy(text+255,"\r"); keys=text;
    submit("INPUT A$",0); submit("PRINT A$",0); CHECK(strlen(output)==256 && output[254]=='x');
    text[255]='x'; strcpy(text+256,"\ryes\r"); keys=text;
    submit("INPUT A$",0); CHECK(strstr(output,"Redo from start")); submit("PRINT A$",0); CHECK(!strcmp(output,"yes\n"));
    strcpy(text+256,"\025ok\r"); keys=text; submit("INPUT A$",0); CHECK(!strstr(output,"Redo from start"));
    submit("PRINT A$",0); CHECK(!strcmp(output,"ok\n"));
    for(i=1;i<=3;++i) { keys="replacement\r"; fail_write=(unsigned char)i; submit("INPUT A$",BASIC_IO); submit("PRINT A$",0); CHECK(!strcmp(output,"ok\n")); }
    submit("NEW",0); keys="new\r"; fail_create=1; submit("INPUT A$",BASIC_MEMORY); CHECK(!allocated[3]);
    keys="new\r"; fail_write=1; submit("INPUT A$",BASIC_IO); CHECK(!allocated[3]);
    keys="one\r\n2\r\nthree\n";
    flow_program("10 INPUT A$:INPUT I:INPUT B$:PRINT A$;I;B$:END\n",0,"? one\n? 2\n? three\none2three\n");
    keys="a\rb\r";
    flow_program("10 FOR I=1 TO 2:GOSUB 100:NEXT I:PRINT B$:END\n100 INPUT A$:B$=B$+A$:RETURN\n",0,"? a\n? b\nab\n");
    keys="\003"; flow_program("10 FOR I=1 TO 2:INPUT A$:NEXT I\n",BASIC_BREAK,"? \n"); CHECK(!b.running && !b.for_count && !b.call_count);
    submit("NEW",0);
}
int main(void) {
    basic_init(&b,&host);
    string_input_tests();
    basic_destroy(&b);
    CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]);
    puts("PASS: BASIC string INPUT editing, limits, storage failures and continuation");
    return 0;
}
#endif
#ifdef BASIC_DEVICE_TESTS
static int device_value(unsigned char index) {
    static const int values[13]={1,2,4,8,257,2,4,8,-128,127,-1,5,1};
    CHECK(index<13); return values[index];
}
static void device_tests(void) {
    unsigned char selector;
    char command[80];
    /* Host test builds have an unknown board profile: each bit is false.
     * Guest tests assert all declared bits on each actual CPU profile. */
    for(selector=0;selector<7;++selector) {
        sprintf(command,"PRINT DEVICE(%u)",(unsigned int)selector);
        submit(command,0); CHECK(!strcmp(output,"0\n"));
    }
    submit("a=3*device(0)+2:PRINT A",0); CHECK(!strcmp(output,"2\n"));
    submit("A=DEVICE(1+1):PRINT A",0); CHECK(!strcmp(output,"0\n"));
    submit("PRINT STR$(DEVICE(0));LEN(STR$(DEVICE(6)))",0); CHECK(!strcmp(output,"01\n"));
    submit("A=DEVICE(0):PRINT A",0); CHECK(!strcmp(output,"0\n"));
    submit("A=DEVICE(-1)",BASIC_RANGE); CHECK(b.variables[0]==0);
    submit("PRINT DEVICE(7)",BASIC_RANGE); submit("PRINT DEVICE(32767)",BASIC_RANGE);
    submit("PRINT DEVICE(1/0)",BASIC_DIVZERO);
    submit("PRINT DEVICE()",BASIC_SYNTAX); submit("PRINT DEVICE(0,1)",BASIC_SYNTAX);
    submit("PRINT DEVICE(0",BASIC_SYNTAX); submit("PRINT DEVICE(\"x\")",BASIC_TYPE);
    submit("PRINT DEVICE(((0)))",0); CHECK(!strcmp(output,"0\n"));
    submit("PRINT DEVICE((((0))))",BASIC_RANGE);
    flow_program("10 A=DEVICE(0):IF A=0 THEN 30\n20 PRINT 99:END\n30 PRINT A\n",0,"0\n");
    b.host.device=device_value;
    submit("PRINT STICK(1);STICK(4);STRIG(1)",0); CHECK(!strcmp(output,"18257\n"));
    submit("A=3*STICK(2)+1:PRINT A",0); CHECK(!strcmp(output,"7\n"));
    submit("PRINT MOUSE(0);MOUSE(1);MOUSE(2);MOUSE(3);MOUSE(4)",0); CHECK(!strcmp(output,"-128127-151\n"));
    submit("PRINT STICK(0)",BASIC_RANGE); submit("PRINT STRIG(5)",BASIC_RANGE);
    submit("PRINT MOUSE(-1)",BASIC_RANGE); submit("PRINT MOUSE(5)",BASIC_RANGE);
    b.host.device=0; submit("PRINT STICK(1)",BASIC_UNSUPPORTED);
    keys="abc"; submit("PRINT LEN(INKEY$);INKEY$",0); CHECK(!strcmp(output,"1b\n") && !strcmp(keys,"c"));
    keys="xyz"; submit("A$=INKEY$+INKEY$:PRINT A$",0); CHECK(!strcmp(output,"xy\n") && !strcmp(keys,"z"));
    keys="ab"; submit("PRINT LEFT$(INKEY$,1)",0); CHECK(!strcmp(output,"a\n") && !strcmp(keys,"b"));
    keys="Z"; submit("PRINT ASC(INKEY$())",0); CHECK(!strcmp(output,"90\n") && !*keys);
    keys=""; submit("PRINT LEN(INKEY$)",0); CHECK(!strcmp(output,"0\n"));
    keys="\003"; submit("PRINT INKEY$",BASIC_BREAK);
    b.host.key=0; submit("PRINT INKEY$",BASIC_UNSUPPORTED); b.host.key=key;
    keys=""; submit("PRINT INKEY$(1)",BASIC_SYNTAX);
    submit("NEW",0);
}
int main(void) {
    basic_init(&b,&host); device_tests(); basic_destroy(&b);
    CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]);
    puts("PASS: BASIC shared device capabilities, expressions and errors" ); return 0;
}
#endif
#ifdef BASIC_FUNCTION_TESTS
#ifdef BASIC_SUBSTRING_TESTS
static void function_tests(void) {
    unsigned int i;
    submit("NEW",0);
    submit("A$=\"abcdef\":PRINT LEFT$(A$,2);RIGHT$(A$,2);MID$(A$,2,3)",0); CHECK(!strcmp(output,"abefbcd\n"));
    submit("PRINT MID$(A$,3);MID$(A$,7);LEFT$(A$,0);RIGHT$(A$,0)",0); CHECK(!strcmp(output,"cdef\n"));
    submit("PRINT LEFT$(A$,32767);RIGHT$(A$,32767);MID$(A$,1,32767)",0); CHECK(!strcmp(output,"abcdefabcdefabcdef\n"));
    submit("PRINT LEFT$(\"\",2);RIGHT$(\"\",2);MID$(\"\",1);MID$(A$,32767)",0); CHECK(!strcmp(output,"\n"));
    submit("PRINT MID$(\"ab\"+\"cd\",2,2);LEFT$(RIGHT$(A$,4),2)",0); CHECK(!strcmp(output,"bccd\n"));
    submit("PRINT RIGHT$(LEFT$(A$,4),2);MID$(MID$(A$,2),2,2)",0); CHECK(!strcmp(output,"cdcd\n"));
    submit("I=2:DIM N(0):N(0)=3:PRINT MID$(A$,I,N(0));LEFT$(A$,1+2)",0); CHECK(!strcmp(output,"bcdabc\n"));
    submit("B$=LEFT$(A$,2)+\":\"+RIGHT$(A$,2):PRINT B$",0); CHECK(!strcmp(output,"ab:ef\n"));
    submit("PRINT LEFT$(A$,-1)",BASIC_RANGE); submit("PRINT RIGHT$(A$,-1)",BASIC_RANGE);
    submit("PRINT MID$(A$,0)",BASIC_RANGE); submit("PRINT MID$(A$,1,-1)",BASIC_RANGE);
    submit("PRINT LEFT$(A$,1/0)",BASIC_DIVZERO); submit("PRINT LEFT$(A$,A$)",BASIC_TYPE);
    submit("PRINT LEFT$(1,1)",BASIC_TYPE); submit("PRINT LEFT$(A$)",BASIC_SYNTAX);
    submit("PRINT LEFT$(A$,1,2)",BASIC_SYNTAX); submit("PRINT MID$(A$,1,)",BASIC_SYNTAX);
    submit("B$=MID$(A$,0)",BASIC_RANGE); submit("PRINT B$",0); CHECK(!strcmp(output,"ab:ef\n"));
    submit("C$=\"abcdefghijklmnop\"",0); for(i=0;i<3;++i) submit("C$=C$+C$",0);
    submit("D$=C$+LEFT$(C$,127)",0); submit("PRINT D$",0); CHECK(strlen(output)==256);
    submit("E$=C$+LEFT$(D$,1):PRINT E$",0); CHECK(strlen(output)==130);
    submit("PRINT MID$(D$,64,4);MID$(D$,128,4);RIGHT$(D$,1)",0); CHECK(!strcmp(output,"pabcpabco\n"));
    submit("E$=LEFT$(D$+D$,1)",BASIC_STRING_LONG); submit("PRINT E$",0); CHECK(strlen(output)==130);
    submit("PRINT LEFT$(LEFT$(LEFT$(D$,2),2),2)",0); CHECK(!strcmp(output,"ab\n"));
    submit("PRINT LEFT$(LEFT$(LEFT$(LEFT$(D$,2),2),2),2)",BASIC_RANGE);
    fail_read=1; submit("B$=LEFT$(A$,1)",BASIC_IO); fail_write=1; submit("B$=LEFT$(A$,1)",BASIC_IO);
    cancel_limit=1; submit("B$=LEFT$(A$,1)",BASIC_BREAK); cancel_limit=1000;
    submit("PRINT B$",0); CHECK(!strcmp(output,"ab:ef\n"));
    flow_program("10 A$=\"abcd\":FOR I=1 TO 2:GOSUB 100:NEXT I:PRINT B$:END\n100 B$=B$+MID$(A$,I,1):RETURN\n",0,"ab\n");
    submit("NEW",0);
}
#else
static void conversion_tests(void) {
    unsigned int i;
    submit("NEW",0);
    submit("PRINT LEN(\"\");LEN(\"ab\"+\"cd\");ASC(\"ABC\")",0); CHECK(!strcmp(output,"0465\n"));
    submit("PRINT ASC(CHR$(0));ASC(CHR$(255));LEN(CHR$(0)+\"x\")",0); CHECK(!strcmp(output,"02552\n"));
    submit("PRINT STR$(-32768);\",\";STR$(32767);\",\";STR$(0)",0); CHECK(!strcmp(output,"-32768,32767,0\n"));
    submit("PRINT VAL(\"  -32768tail\");VAL(\"+32767\");VAL(\"bad\");VAL(\"\")",0); CHECK(!strcmp(output,"-327683276700\n"));
    submit("PRINT VAL(\"1.5\");VAL(\"1E2\");VAL(\"+ 12\");VAL(\"12 34\")",0); CHECK(!strcmp(output,"11012\n"));
    submit("A$=\"-32768\":N=VAL(A$):PRINT N;LEN(A$)",0); CHECK(!strcmp(output,"-327686\n"));
    submit("N=((LEN(A$)))",0); CHECK(b.variables[13]==6);
    submit("N=(((LEN(A$))))",BASIC_RANGE); submit("N=VAL(A$)",0);
    submit("N=-VAL(A$)",BASIC_RANGE); CHECK(b.variables[13]==-32768L);
    submit("N=-VAL(\"-12\")*2:PRINT N",0); CHECK(!strcmp(output,"24\n"));
    submit("PRINT \"X\"+STR$(VAL(A$))+\"Y\"",0); CHECK(!strcmp(output,"X-32768Y\n"));
    submit("A$=STR$(LEN(A$)):PRINT A$",0); CHECK(!strcmp(output,"6\n"));
    submit("PRINT LEN(LEFT$(\"abcd\",2));ASC(RIGHT$(\"xy\",1));VAL(STR$(-7))",0); CHECK(!strcmp(output,"2121-7\n"));
    submit("PRINT CHR$(-1)",BASIC_RANGE); submit("PRINT CHR$(256)",BASIC_RANGE);
    submit("PRINT ASC(\"\")",BASIC_RANGE); submit("PRINT VAL(\"32768\")",BASIC_RANGE);
    submit("PRINT VAL(\"-32769\")",BASIC_RANGE); submit("PRINT LEN(3)",BASIC_TYPE);
    submit("PRINT STR$(\"x\")",BASIC_TYPE); submit("PRINT CHR$(\"x\")",BASIC_TYPE);
    submit("PRINT LEN(\"x\",1)",BASIC_SYNTAX); submit("PRINT VAL(\"7\"",BASIC_SYNTAX);
    submit("PRINT LEN(STR$(LEN(STR$(1))))",BASIC_RANGE);
    submit("C$=\" \"",0); for(i=0;i<7;++i) submit("C$=C$+C$",0);
    submit("C$=C$+LEFT$(C$,127):PRINT LEN(C$);VAL(C$)",0); CHECK(!strcmp(output,"2550\n"));
    submit("C$=LEFT$(C$,250)+\"32767\":N=VAL(C$):PRINT N",0); CHECK(!strcmp(output,"32767\n"));
    submit("C$=LEFT$(C$,249)+\"-32768\":PRINT VAL(C$)",0); CHECK(!strcmp(output,"-32768\n"));
    submit("A$=\"abcd\":DIM Q(LEN(A$)):Q(LEN(A$))=ASC(\"Z\")",0);
    keys="9\r"; submit("INPUT Q(LEN(A$)-1):PRINT Q(3)",0); CHECK(strstr(output,"9\n"));
    submit("PRINT Q(LEN(A$));LEFT$(A$,LEN(A$)-2);MID$(A$,VAL(\"2\"))",0); CHECK(!strcmp(output,"90abbcd\n"));
    flow_program("10 A$=\"abc\":S=0:FOR I=LEN(\"\") TO LEN(A$)-1\n20 S=S+ASC(MID$(A$,I+1,1)):NEXT I\n30 IF S=VAL(\"294\") THEN 50\n40 PRINT 0:END\n50 GOSUB 100:PRINT S:END\n100 S=S+LEN(A$):RETURN\n",0,"297\n");
    submit("LIST",0); CHECK(strstr(output,"LEN(A$)") && !memchr(output,BASIC_INLINE_NUMBER,used));
    submit("SAVE \"TEST.BAS\"",0); CHECK(strstr(disk,"ASC(MID$") && !strchr(disk,BASIC_INLINE_NUMBER));
    submit("LOAD \"TEST.BAS\"",0); submit("RUN",0); CHECK(!strcmp(output,"297\n"));
    flow_program("10 FOR I=LEN(\"xx\") TO VAL(\"1\"):N=VAL(\"32768\"):NEXT I\n20 PRINT 5\n",0,"5\n");
    flow_program("10 A$=\"x\":N=LEN(A$):A$=\"long\":PRINT N;LEN(A$)\n",0,"14\n");
    flow_program("10 FOR I=1 TO 2:N=VAL(\"32768\"):NEXT I\n",BASIC_RANGE,"");
    CHECK(!b.running && !b.for_count && !b.call_count && !b.pending);
    submit("NEW",0);
}
#endif
int main(void) {
    basic_init(&b,&host);
#ifdef BASIC_SUBSTRING_TESTS
    function_tests();
#else
    conversion_tests();
#endif
    basic_destroy(&b);
    CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]);
    puts("PASS: BASIC substring functions, nesting, boundaries and failure preservation"); return 0;
}
#endif
#if !defined(BASIC_INPUT_TESTS) && !defined(BASIC_FUNCTION_TESTS) && !defined(BASIC_FLOW_TESTS) && !defined(BASIC_STRING_TESTS) && !defined(BASIC_ARRAY_TESTS) && !defined(BASIC_COMPARE_TESTS) && !defined(BASIC_MUTATION_TESTS) && !defined(BASIC_STRARRAY_TESTS) && !defined(BASIC_DEVICE_TESTS) && !defined(BASIC_IF_TESTS)
#include "crc.inc"
int main(void)
{
    char before[BASIC_PROGRAM_BYTES],line[80]; unsigned int i,at,n,prefix,calls;
    basic_init(&b,&host);
    crc_tests();



    submit("10 A=16",0); submit("20 A=A+1:PRINT A",0);
    submit("LIST 10",0); CHECK(!strcmp(output,"10 A=16\n"));
    submit("LIST -19",0); CHECK(!strcmp(output,"10 A=16\n"));
    submit("LIST 15-30",0); CHECK(!strcmp(output,"20 A=A+1:PRINT A\n"));
    submit("LIST 20-",0); CHECK(!strcmp(output,"20 A=A+1:PRINT A\n"));
    submit("LIST 11-19",0); CHECK(!used);
    submit("LIST BAD",BASIC_SYNTAX);
    submit("RUN 20",0); CHECK(!strcmp(output,"1\n"));
    submit("RUN 15",BASIC_MISSING_LINE); submit("RUN 20 BAD",BASIC_SYNTAX);
    submit("DIM M(2,3):M(0,1)=8:CLEAR",0);
    submit("PRINT M(0,1)",BASIC_ARRAY); submit("PRINT A",0); CHECK(!strcmp(output,"0\n"));
    submit("NEW",0);
    submit("pRiNt 2+3*4;(2+3)*4",0); CHECK(!strcmp(output,"1420\n"));
    submit("PRINT -32768;32767;(-7/2)",0); CHECK(!strcmp(output,"-3276832767-3\n"));
    submit("PRINT 32767+1",BASIC_RANGE); submit("PRINT -32768/-1",BASIC_RANGE);
    submit("PRINT ABS(-32767);SGN(-1);SGN(0);SGN(1)",0); CHECK(!strcmp(output,"32767-101\n"));
    submit("PRINT MOD(7,3);MOD(-7,3);MOD(7,-3);MOD(-32768,-1)",0); CHECK(!strcmp(output,"1-110\n"));
    submit("PRINT ABS(-32768)",BASIC_RANGE); submit("PRINT MOD(1,0)",BASIC_DIVZERO);
    submit("PRINT MOD(1)",BASIC_SYNTAX); submit("PRINT SGN(1,2)",BASIC_SYNTAX);
    submit("PRINT RND(0)",BASIC_RANGE); submit("PRINT RND(-1)",BASIC_RANGE);
    submit("RANDOMIZE 1:A=RND(100):B=RND(100)",0); CHECK(b.variables[0]==80 && b.variables[1]==40);
    submit("RANDOMIZE 1:PRINT STR$(RND(100));RND(100)",0); CHECK(!strcmp(output,"8040\n"));
    submit("RANDOMIZE 1:PRINT LEN(STR$(RND(100)));RND(100)",0); CHECK(!strcmp(output,"240\n"));
    submit("RANDOMIZE 0:A=RND(100)",0); CHECK(b.variables[0]==80);
    submit("RANDOMIZE 1:A=RND(32767):RANDOMIZE 1:B=RND(32767)",0); CHECK(b.variables[0]==b.variables[1]);
    submit("PRINT RND(RND(1)+1)",0); CHECK(!strcmp(output,"0\n"));
    submit("PRINT MOD(ABS(-9),SGN(2)+1)",0); CHECK(!strcmp(output,"1\n"));
    submit(" run X",BASIC_SYNTAX); submit("LiSt:PRINT 1",BASIC_SYNTAX);
    submit("nEw X",BASIC_SYNTAX);
    submit("PRINT 1/0",BASIC_DIVZERO); submit("PRINT (((((1)))))",BASIC_RANGE);
    submit("PRINT 1<2;1>=2;2<>3",0); CHECK(!strcmp(output,"-10-1\n"));
    submit("PRINT \"a:b\";:PRINT \"c\"",0); CHECK(!strcmp(output,"a:bc\n"));
    submit("AB=1",BASIC_SYNTAX); submit("PRINTX 1",BASIC_SYNTAX);
    submit("PRINT1 1",BASIC_SYNTAX); submit("REM2",BASIC_SYNTAX);
    submit("END1",BASIC_SYNTAX); submit("STOPX",BASIC_SYNTAX);
    submit("READ1 A",BASIC_SYNTAX); submit("GOTOX 10",BASIC_SYNTAX);
    submit("NEXT1",BASIC_SYNTAX); submit("RETURN2",BASIC_SYNTAX);
    submit("pRiNt\t7",0); CHECK(!strcmp(output,"7\n"));
    submit("lEt Z=8:PRINT Z",0); CHECK(!strcmp(output,"8\n"));
    for(i=0;i<26;++i) {
        sprintf(line,"%c=%u",'a'+i,i); submit(line,0); CHECK(b.variables[i]==(int)i);
    }
    submit("GOTO 10",BASIC_UNSUPPORTED);
    submit("FILES",BASIC_UNSUPPORTED); submit("FILES \"GAMES\"",BASIC_UNSUPPORTED);
    submit("FILES A$",BASIC_SYNTAX); submit("FILES \"\"",BASIC_SYNTAX);
    submit("FILES \"GAMES\"+\"x\"",BASIC_SYNTAX); submit("FILESX",BASIC_SYNTAX);
    submit("30 PRINT A",0); submit("10 A=1",0); submit("20 A=A+2",0);
    submit("LIST",0); CHECK(!strcmp(output,"10 A=1\n20 A=A+2\n30 PRINT A\n"));
    submit("20 A=A+3",0); submit("RUN",0); CHECK(!strcmp(output,"4\n"));
    submit("20",0); submit("RUN",0); CHECK(!strcmp(output,"1\n"));
    submit("NEW",0); submit("10 A=A+1:PRINT A",0); submit("20 IF A<3 THEN 10",0);
    submit("30 END",0); submit("RUN",0); CHECK(!strcmp(output,"1\n2\n3\n"));
    submit("SAVE \"TEST.BAS\"",0); strcpy(before,program());
    calls=save_calls;
    submit("SAVE \"BASIC.COM\"",BASIC_IO); submit("SAVE \"OS\\basic.ovl\"",BASIC_IO);
    submit("SAVE \"A:BasicIO.OVL\"",BASIC_IO); submit("SAVE \"a:/os/basicstr.ovl\"",BASIC_IO);
    submit("SAVE \"Basicmem.OVL\"",BASIC_IO); submit("SAVE \"basicctl.ovl\"",BASIC_IO);
    submit("SAVE \"basicdev.ovl\"",BASIC_IO); submit("SAVE \"FWRITE.OVL\"",BASIC_IO);
    CHECK(save_calls==calls);
    submit("SAVE \"X.BAS\"",BASIC_IO); CHECK(save_calls==calls+1);
    submit("NEW",0); submit("LOAD \"TEST.BAS\"",0); CHECK(!strcmp(before,program()));
    submit("LOAD \"MISSING.BAS\"",BASIC_IO); CHECK(!strcmp(before,program()));
    strcpy(disk,"20 END\n10 PRINT 1\n"); submit("LOAD \"TEST.BAS\"",BASIC_SYNTAX); CHECK(!strcmp(before,program()));
    strcpy(disk,"10 PRINT 7"); submit("LOAD \"TEST.BAS\"",0); submit("RUN",0); CHECK(!strcmp(output,"7\n"));
    submit("10 GOTO 99",0); submit("RUN",BASIC_MISSING_LINE); CHECK(b.line==10);
    basic_report(&b); CHECK(!strcmp(output,"? Missing line in 10\n"));
    submit("10 GOTO 10",0); submit("RUN",BASIC_BREAK);
    submit("LED 2,1",0); CHECK(led_index==2 && led_on==1);
    submit("LED 3,1",BASIC_RANGE); submit("LED 1,2",BASIC_RANGE);
    strcpy(before,program()); fail_write=1; submit("5 PRINT 99",BASIC_IO); CHECK(!strcmp(before,program()));
    fail_read=1; submit("5 PRINT 99",BASIC_IO); CHECK(!strcmp(before,program()));
    submit("NEW",0);
    for(i=1;i<=2000;++i) {
        sprintf(line,"%u REM 012345678901234567890123456789",i);
        if(basic_submit(&b,line)==BASIC_FULL) break;
    }
    CHECK(i<2000); strcpy(before,program()); submit("32000 REM 012345678901234567890123456789012345678901234567890123456789",BASIC_FULL); CHECK(!strcmp(before,program()));
    /* Exactly full normalized source, including a cross-bank final record. */
    at=0; i=1;
    while(at<BASIC_PROGRAM_BYTES-1) {
        n=BASIC_PROGRAM_BYTES-1-at; if(n>64) n=64;
        sprintf(line,"%u REM ",i++); prefix=(unsigned int)strlen(line);
        CHECK(n>prefix); memcpy(disk+at,line,prefix);
        memset(disk+at+prefix,'X',n-prefix-1); disk[at+n-1]='\n'; at+=n;
    }
    disk[at]=0; submit("LOAD \"TEST.BAS\"",0); CHECK(b.used==BASIC_PROGRAM_BYTES-1);
    strcpy(before,program()); submit("32767 REM X",BASIC_FULL); CHECK(!strcmp(before,program()));
    submit("SAVE \"TEST.BAS\"",0); CHECK(!strcmp(disk,before));
    disk[at-1]=0; submit("LOAD \"TEST.BAS\"",0); CHECK(b.used==at);
    disk[at-1]='X'; disk[at]=0;
    submit("LOAD \"TEST.BAS\"",BASIC_FULL); CHECK(!strcmp(before,program()));
    puts("PASS: BASIC expressions, exact capacity, editing, transactional load/save, LED and break");
    basic_destroy(&b); CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]);
    fail_create=2; basic_init(&b,&host); CHECK(b.error==BASIC_FULL && !allocated[0] && !allocated[1] && !allocated[2] && !allocated[3]);
    basic_destroy(&b);
    return 0;
}

#endif

#ifdef BASIC_COMPARE_TESTS
#include "compare.inc"
#endif
#ifdef BASIC_MUTATION_TESTS
#include "mutation.inc"
#endif
#ifdef BASIC_STRARRAY_TESTS
#include "strarray.inc"
#endif
