#include "basic.h"
#include "basic_io.h"
#include "app_overlay_crc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)) { printf("FAIL line %u: %s\n",(unsigned int)__LINE__,#c); exit(1); } } while(0)
static basic b;
static char output[2048],disk[BASIC_PROGRAM_BYTES+80],stores[3][BASIC_PROGRAM_BYTES];
static unsigned char allocated[3],fail_read,fail_write,fail_create;
static unsigned int used,steps,led_index,led_on,cancel_limit=1000;
static void put(char c) { CHECK(used+1<sizeof output); output[used++]=c; output[used]=0; }
static unsigned char cancel(void) { return (unsigned char)(++steps>cancel_limit); }
static unsigned char create(const char* name,unsigned int capacity,unsigned char* id) {
    unsigned char i; (void)name; CHECK(capacity==BASIC_PROGRAM_BYTES);
    if(fail_create && --fail_create==0) { *id=0; return 0; }
    for(i=0;i<3;++i) if(!allocated[i]) { allocated[i]=1; *id=i; return 1; }
    *id=0; return 0;
}
static void release(unsigned char id) { CHECK(id<3 && allocated[id]); allocated[id]=0; }
static unsigned char read_store(basic* state,unsigned char id,unsigned int at,char* dst,unsigned int n) {
    (void)state; CHECK(id<3 && allocated[id] && at<=BASIC_PROGRAM_BYTES && n<=BASIC_PROGRAM_BYTES-at);
    if(fail_read) { fail_read=0; return 0; }
    memcpy(dst,stores[id]+at,n); return 1;
}
static unsigned char write_store(basic* state,unsigned char id,unsigned int at,const char* src,unsigned int n) {
    (void)state; CHECK(id<3 && allocated[id] && at<=BASIC_PROGRAM_BYTES && n<=BASIC_PROGRAM_BYTES-at);
    if(fail_write) { fail_write=0; return 0; }
    memcpy(stores[id]+at,src,n); return 1;
}
static unsigned char load(basic* state,const char* name,unsigned char id,unsigned int* length) {
    unsigned int n=(unsigned int)strlen(disk); (void)state;
    if(strcmp(name,"TEST.BAS") || n>=BASIC_PROGRAM_BYTES) return 0;
    memcpy(stores[id],disk,n); *length=n; return 1;
}
static unsigned char save(const char* name,unsigned char id,unsigned int size) {
    if(strcmp(name,"TEST.BAS") || size>=sizeof disk) return 0;
    memcpy(disk,stores[id],size); disk[size]=0; return 1;
}
static const char* program(void) { stores[b.active][b.used]=0; return stores[b.active]; }
static unsigned char led(unsigned int index,unsigned int on) { led_index=index; led_on=on; return 1; }
static const char* keys;
static int key(void) { CHECK(keys && *keys); return (unsigned char)*keys++; }
static const basic_host host={put,cancel,load,save,led,create,release,read_store,write_store,key};
static void submit(const char *s,unsigned char error)
{ unsigned char result; used=steps=0; output[0]=0; result=basic_submit(&b,s);
  while(b.request && !b.error) { basic_io_execute(&b,read_store); result=basic_resume(&b); }
  if(result!=error) printf("Input: %s; result %u, expected %u\n",s,(unsigned int)result,(unsigned int)error);
  CHECK(result==error); }
static void flow_program(const char* text,unsigned char error,const char* expected) {
    strcpy(disk,text); submit("LOAD \"TEST.BAS\"",0); submit("RUN",error);
    CHECK(!strcmp(output,expected)); CHECK(!b.running && !b.for_count && !b.call_count);
}
static void flow_tests(void) {
    submit("FOR I=1 TO 3",BASIC_UNSUPPORTED); submit("NEXT",BASIC_UNSUPPORTED);
    submit("GOSUB 10",BASIC_UNSUPPORTED); submit("RETURN",BASIC_UNSUPPORTED);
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
    submit("NEW",0);
}
static void io_tests(void) {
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
    flow_program("10 READ A,B\n20 DATA 5\n",BASIC_OUT_DATA,""); CHECK(b.variables[0]==5);
    flow_program("10 READ A\n20 DATA 32768\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A\n20 DATA 1+2\n",BASIC_BAD_DATA,"");
    flow_program("10 READ A\n20 DATA \"TEXT\"\n",BASIC_BAD_DATA,"");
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
}
static void array_tests(void) {
    char command[80]; unsigned int maximum=BASIC_ARRAY_BYTES/2-2;
    submit("NEW",0);
    submit("PRINT A(0)",BASIC_ARRAY); submit("A(0)=3",BASIC_ARRAY);
    submit("DIM A(2)",0); submit("PRINT A(0);A(1);A(2)",0); CHECK(!strcmp(output,"000\n"));
    submit("A=9:A(0)=-32768:A(2)=32767:PRINT A;A(0);A(2)",0);
    CHECK(!strcmp(output,"9-3276832767\n"));
    submit("DIM A(3)",BASIC_REDIM); submit("PRINT A(0)",0); CHECK(!strcmp(output,"-32768\n"));
    submit("A(-1)=2",BASIC_SUBSCRIPT); submit("PRINT A(3)",BASIC_SUBSCRIPT);
    submit("PRINT A(32767+1)",BASIC_RANGE); submit("PRINT A(1,2)",BASIC_SYNTAX);
    submit("DIM B(-1)",BASIC_SUBSCRIPT); submit("DIM BB(2)",BASIC_SYNTAX);
    submit("DIM B(1,2)",BASIC_SYNTAX); submit("DIM B",BASIC_SYNTAX);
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
    cancel_limit=2; submit("DIM A(200)",BASIC_BREAK); cancel_limit=1000;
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
static unsigned int crc_reference(unsigned int value,unsigned char byte) {
    unsigned char bit; unsigned short v=(unsigned short)(value^((unsigned int)byte<<8));
    for(bit=0;bit<8;++bit) {
        if(v&0x8000U) v=(unsigned short)((v<<1)^0x1021U);
        else v=(unsigned short)(v<<1);
    }
    return v;
}
static void crc_tests(void) {
    static const unsigned int seeds[]={0,1,0x1021U,0x7FFFU,0x8000U,0xFFFFU};
    unsigned int i,j,fast=0xFFFFU,slow=0xFFFFU; const char* p="123456789";
    while(*p) fast=app_overlay_crc16(fast,(unsigned char)*p++);
    CHECK(fast==0x29B1U);
    for(i=0;i<sizeof seeds/sizeof seeds[0];++i) for(j=0;j<256;++j)
        CHECK(app_overlay_crc16(seeds[i],(unsigned char)j)==crc_reference(seeds[i],(unsigned char)j));
    fast=0xFFFFU;
    for(i=0;i<32768U;++i) {
        unsigned char byte=(unsigned char)(i*13+(i>>8));
        fast=app_overlay_crc16(fast,byte); slow=crc_reference(slow,byte);
    }
    CHECK(fast==slow);
}
int main(void)
{
    char before[BASIC_PROGRAM_BYTES],line[80]; unsigned int i,at,n,prefix;
    basic_init(&b,&host);
    crc_tests();
    flow_tests();
    io_tests();
    array_tests();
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
    submit("SAVE \"TEST.BAS\"",0); strcpy(before,program());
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
    basic_destroy(&b); CHECK(!allocated[0] && !allocated[1] && !allocated[2] && !allocated[2]);
    fail_create=2; basic_init(&b,&host); CHECK(b.error==BASIC_FULL && !allocated[0] && !allocated[1] && !allocated[2] && !allocated[2]);
    basic_destroy(&b);
    return 0;
}
