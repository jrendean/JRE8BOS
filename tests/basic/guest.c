/* Acceptance through the existing emulator, unchanged ROM/OS/SD/CPU models. */
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static emu_machine *machine;
static emu_runner runner;
static char serial[131072];
static unsigned int used;
static int profile;
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"FAIL %u: %s\n%s\n",__LINE__,#c,serial); exit(1); } } while(0)
static void output(void *context,emu_tick tick,uint8_t data)
{ (void)context; (void)tick; CHECK(used+1<sizeof serial); serial[used++]=(char)data; }
#include "profile.h"
static void cycles(uint64_t n) { CHECK(emu_runner_cycles(&runner,n)==EMU_OK); }
static void send_byte(uint8_t byte) {
    uint64_t start=runner.cycles;
    CHECK(emu_uart_queue_input(&machine->uart,&byte,1,machine->now)==EMU_OK);
    while(machine->uart.input_count || machine->uart.rx_busy || machine->uart.rx_count) {
        CHECK(runner.cycles-start<UINT64_C(100000000)); cycles(1000);
    }
}
static void wait(unsigned int offset,const char *text)
{
    uint64_t start=runner.cycles;
    while(!strstr(serial+offset,text) && runner.cycles-start<UINT64_C(1200000000)) cycles(50000);
    if(!strstr(serial+offset,text)) {
        emu_cpu_state state=emu_cpu_inspect(runner.cpu);
        fprintf(stderr,"Timeout after %llu cycles at PC %04X, bank %u enabled %u\n",
            (unsigned long long)(runner.cycles-start),state.pc,machine->mmu.bank,machine->mmu.bank_enabled);
    }
    CHECK(strstr(serial+offset,text));
    while(machine->uart.tx_busy || machine->uart.tx_count) cycles(1000);
}
static unsigned int command(const char *text,const char *prompt)
{
    uint64_t attribution[PROF_KINDS],calls[PROF_KINDS];
    unsigned int offset=used,i; uint64_t started=runner.cycles,reads=machine->vera.card.reads; clock_t host_start=clock();
    if(prof_enabled && !strcmp(text,"BASIC\r")) runner.trace=prof_trace;
    if(prof_enabled && !strcmp(text,"BASIC\r")) { prof_depth=prof_role=prof_sync=0; runner.trace=prof_trace; }
    memcpy(attribution,prof_cycles,sizeof attribution); memcpy(calls,prof_calls,sizeof calls);
    for(i=0;text[i];++i) {
        send_byte((uint8_t)text[i]);
    }
    wait(offset,prompt);
    if(profile) { printf("STEP %.*s: cycles=%llu sd_reads=%llu host_s=%.3f\n",(int)strcspn(text,"\r\n"),text,
        (unsigned long long)(runner.cycles-started),(unsigned long long)(machine->vera.card.reads-reads),
        (double)(clock()-host_start)/CLOCKS_PER_SEC); fflush(stdout); }
    prof_report(attribution,calls);
    return offset;
}
int main(int argc,char **argv)
{
    unsigned int offset; const char* test=argc==5?argv[4]:"normal";
    profile=getenv("JRE8BOS_BASIC_TIMING")!=NULL || !strcmp(test,"benchmark");
    CHECK(argc==4 || argc==5); machine=malloc(sizeof *machine); CHECK(machine);
    CHECK(emu_board_find(argv[1])); emu_machine_init(machine,emu_board_find(argv[1]));
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK);
    CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK); machine->uart.output=output;
    CHECK(!machine->vera_irq_connected && !machine->uart_irq_connected);
    basic_profile_init(argv[1]);
    wait(0,"A:\\>");
    offset=command("BNKTEST\r","A:\\>"); CHECK(strstr(serial+offset,"PASS BANK WRITE") && !machine->mmu.bank_enabled);
    if(!strncmp(test,"engine-",7)) {
        offset=command("BASIC\r","A:\\>"); CHECK(strstr(serial+offset,"cannot load OS\\BASIC.OVL"));
        goto finished;
    }
    command("BASIC\r","Ready");
    if(!strcmp(test,"performance")) {
        puts("WORKLOAD scalar");
        command("10 S=0:FOR I=1 TO 20:S=S+I:NEXT I:PRINT S\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"210\r\n"));
        command("NEW\r","Ready"); puts("WORKLOAD array");
        command("10 DIM A(3):FOR I=0 TO 3:A(I)=I+1:NEXT I:PRINT A(3)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"4\r\n"));
        command("NEW\r","Ready"); puts("WORKLOAD string");
        command("10 FOR I=1 TO 3:A$=A$+\"x\":NEXT I\r","Ready");
        command("20 MID$(A$,2,1)=\"Y\":PRINT A$\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"xYx\r\n"));
        command("NEW\r","Ready"); puts("WORKLOAD functions");
        command("10 FOR I=1 TO 3:N=LEN(\"abc\"):NEXT I:PRINT N\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"3\r\n"));
        command("NEW\r","Ready"); puts("WORKLOAD print");
        offset=command("PRINT 1:PRINT 2:PRINT 3\r","Ready"); CHECK(strstr(serial+offset,"1\r\n2\r\n3\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"benchmark")) {
        offset=command("PRINT 1\r","Ready"); CHECK(strstr(serial+offset,"1\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"smoke")) {
        command("10 A=2\r","Ready"); command("20 PRINT A*3\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"6\r\n"));
        offset=command("SAVE \"QUICK.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("NEW\r","Ready"); command("LOAD \"QUICK.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"6\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"io-",3)) {
        command("NEW\r","Ready"); command("10 READ A:PRINT A:END\r","Ready"); command("20 DATA 7\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"20 DATA 7"));
        offset=command("A=9\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"io")) {
        command("INPUT \"NUMBER\";A\r","NUMBER? ");
        offset=command("bad\r","NUMBER? "); CHECK(strstr(serial+offset,"Redo from start"));
        command("32768\r","NUMBER? "); command("-32768\r","Ready");
        offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset,"-32768\r\n"));
        command("INPUT A\r","? "); offset=command("\003","Ready"); CHECK(strstr(serial+offset,"Break"));
        offset=command("SAVE \"OS\\BASICIO.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("BYE\r","A:\\>");
        command("BASIC BASIC\\INPUT.BAS\r","FIRST? "); command("3\r","SECOND? ");
        offset=command("4\r","A:\\>"); CHECK(strstr(serial+offset,"SUM=7"));
        offset=command("BASIC BASIC\\DATA.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"DATA SUM=18") && strstr(serial+offset,"FIRST=3, SECOND=-2"));
        offset=command("BASIC IOBANK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"-3276832767") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strncmp(test,"mem-",4)) {
        command("10 DIM A$(0)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error in 10"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"10 DIM A$(0)"));
        offset=command("A=9:PRINT A\r","Ready"); CHECK(strstr(serial+offset,"9\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"string-depth")) {
        command("DIM A$(0):A$(0)=\"x\"\r","Ready");
        offset=command("PRINT LEN(A$(0))\r","Ready"); CHECK(strstr(serial+offset,"1\r\n"));
        offset=command("PRINT LEN(A$(LEN(STR$(0))))\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT A$(0)\r","Ready"); CHECK(strstr(serial+offset,"x\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"extended-strings")) {
        offset=command("DIM A$(100),Q(1):A$=\"scalar\":A$(100)=\"abcdef\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("MID$(A$(100),2,4)=A$(100):PRINT A$;A$(100)\r","Ready"); CHECK(strstr(serial+offset,"scalaraabcdf\r\n"));
        offset=command("N=(A$(100)=\"aabcdf\"):PRINT N;CHR$(255)>CHR$(0)\r","Ready"); CHECK(strstr(serial+offset,"-1-1\r\n"));
        command("INPUT \"ARRAY\";A$(100)\r","ARRAY? "); command("kept\r","Ready");
        offset=command("PRINT A$(100);LEN(A$(0));(\"a\")<(\"b\")\r","Ready"); CHECK(strstr(serial+offset,"kept0-1\r\n"));
        offset=command("DIM B$(0)\r","Ready"); CHECK(strstr(serial+offset,"Out of memory"));
        offset=command("A$(101)=\"bad\"\r","Ready"); CHECK(strstr(serial+offset,"Subscript out of range"));
        offset=command("SAVE \"OS\\BASICMEM.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("NEW\r","Ready"); command("LOAD \"BASIC\\STREXT.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"STRINGS COMPLETE") && !strstr(serial+offset,"? "));
        offset=command("SAVE \"EXTCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("NEW\r","Ready"); command("LOAD \"EXTCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"STRINGS COMPLETE"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"conversions")) {
        command("LOAD \"BASIC\\STRALL.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"LEN=7") && strstr(serial+offset,"ASC=74") && strstr(serial+offset,"CHR=A") &&
            strstr(serial+offset,"STR=-32768") && strstr(serial+offset,"VAL=-123") && strstr(serial+offset,"ARRAY=90") && strstr(serial+offset,"SUM=509") && strstr(serial+offset,"FUNCTIONS OK"));
        offset=command("A$=\"-32768\":N=VAL(A$):PRINT N;LEN(A$)\r","Ready"); CHECK(strstr(serial+offset,"-327686\r\n"));
        offset=command("N=((LEN(A$)))\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("N=(((LEN(A$))))\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("N=VAL(A$)\r","Ready");
        offset=command("N=-VAL(A$)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT N;-VAL(\"-12\")*2\r","Ready"); CHECK(strstr(serial+offset,"-3276824\r\n"));
        offset=command("PRINT ASC(CHR$(0));ASC(CHR$(255));LEN(CHR$(0)+\"x\")\r","Ready"); CHECK(strstr(serial+offset,"02552\r\n"));
        offset=command("PRINT \"X\"+STR$(VAL(A$))+\"Y\"\r","Ready"); CHECK(strstr(serial+offset,"X-32768Y\r\n"));
        offset=command("PRINT VAL(\"1.5\");VAL(\"bad\");VAL(\"\");STR$(32767)\r","Ready"); CHECK(strstr(serial+offset,"10032767\r\n"));
        offset=command("PRINT ASC(\"\")\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT CHR$(256)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT VAL(\"32768\")\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("C$=\" \"\r","Ready");
        command("C$=C$+C$:C$=C$+C$:C$=C$+C$:C$=C$+C$\r","Ready");
        command("C$=C$+C$:C$=C$+C$:C$=C$+C$:C$=C$+LEFT$(C$,127)\r","Ready");
        offset=command("PRINT LEN(C$);VAL(C$)\r","Ready"); CHECK(strstr(serial+offset,"2550\r\n"));
        command("C$=LEFT$(C$,249)+\"-32768\"\r","Ready");
        offset=command("N=VAL(C$):PRINT N\r","Ready"); CHECK(strstr(serial+offset,"-32768\r\n"));
        command("INPUT Q(LEN(\"abc\"))\r","? "); command("9\r","Ready");
        offset=command("PRINT Q(3)\r","Ready"); CHECK(strstr(serial+offset,"9\r\n"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"ASC(MID$(A$") && !strchr(serial+offset,1));
        offset=command("SAVE \"ALLCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("NEW\r","Ready"); command("LOAD \"ALLCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"FUNCTIONS OK"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"str-",4)) {
        command("10 A=2:PRINT A\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error in 10"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"10 A=2:PRINT A"));
        offset=command("A=9:DIM B(0)\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("INPUT C$\r","? "); offset=command("kept\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"functions")) {
        command("LOAD \"BASIC\\STRFUNC.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"LEFT=JRE") && strstr(serial+offset,"RIGHT=BOS") &&
            strstr(serial+offset,"MIDDLE=8B") && strstr(serial+offset,"TAIL=8BOS") && strstr(serial+offset,"NESTED=8B") && strstr(serial+offset,"JRE 8BOS"));
        offset=command("PRINT LEFT$(A$,0);RIGHT$(A$,99);MID$(A$,99)\r","Ready"); CHECK(strstr(serial+offset,"JRE8BOS\r\n"));
        offset=command("PRINT MID$(A$,0)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("B$=LEFT$(A$,-1)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT B$\r","Ready"); CHECK(strstr(serial+offset,"JRE 8BOS\r\n"));
        command("C$=\"abcdefghijklmnop\":C$=C$+C$:C$=C$+C$:C$=C$+C$\r","Ready");
        offset=command("D$=C$+LEFT$(C$,127)\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT MID$(D$,64,4);MID$(D$,128,4);RIGHT$(D$,1)\r","Ready"); CHECK(strstr(serial+offset,"pabcpabco\r\n"));
        offset=command("PRINT LEFT$(D$+D$,1)\r","Ready"); CHECK(strstr(serial+offset,"String too long"));
        offset=command("E$=C$+LEFT$(D$,1):PRINT RIGHT$(E$,2)\r","Ready"); CHECK(strstr(serial+offset,"pa\r\n"));
        offset=command("PRINT LEFT$(LEFT$(LEFT$(D$,2),2),2)\r","Ready"); CHECK(strstr(serial+offset,"ab\r\n"));
        offset=command("PRINT LEFT$(LEFT$(LEFT$(LEFT$(D$,2),2),2),2)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SAVE \"FNCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("SAVE \"OS\\BASICSTR.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("BYE\r","A:\\>");
        offset=command("BASIC FNCOPY.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"NESTED=8B"));
        goto finished;
    }
    if(!strcmp(test,"string-input")) {
        char text[270]; unsigned int i;
        command("INPUT \"NAME\";A$\r","NAME? "); command("  Ada, \"J\": hi  \r","Ready");
        offset=command("PRINT \"[\";A$;\"]\"\r","Ready"); CHECK(strstr(serial+offset,"[  Ada, \"J\": hi  ]\r\n"));
        command("INPUT A$\r","? "); command("junk\025ab\bc\177D\r","Ready");
        offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"aD\r\n"));
        command("INPUT A$\r","? "); offset=command("changed\003","Ready"); CHECK(strstr(serial+offset,"Break"));
        offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"aD\r\n"));
        for(i=0;i<255;++i) text[i]='x'; text[255]='\r'; text[256]=0;
        command("INPUT A$\r","? "); command(text,"Ready");
        offset=command("PRINT A$+\"x\"\r","Ready"); CHECK(strstr(serial+offset,"String too long"));
        text[255]='x'; strcpy(text+256,"\rok\r");
        command("INPUT A$\r","? "); offset=command(text,"Ready"); CHECK(strstr(serial+offset,"Redo from start"));
        offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"ok\r\n"));
        command("INPUT A$\r","? "); command("\r","Ready");
        offset=command("PRINT \"[\";A$;\"]\"\r","Ready"); CHECK(strstr(serial+offset,"[]\r\n"));
        command("INPUT A$:INPUT N:INPUT B$:PRINT A$;N;B$\r","? ");
        offset=command("one\r\n2\r\nthree\n","Ready"); CHECK(strstr(serial+offset,"one2three\r\n"));
        command("BYE\r","A:\\>");
        command("BASIC BASIC\\INPUTSTR.BAS\r","NAME? "); command("Grace\r","CITY? ");
        offset=command("Zurich\r","A:\\>"); CHECK(strstr(serial+offset,"HELLO, Grace") && strstr(serial+offset,"CITY=Zurich"));
        goto finished;
    }
    if(!strcmp(test,"strings")) {
        command("LOAD \"BASIC\\STRINGS.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!") && strstr(serial+offset,"INDEPENDENT=7,8,JRE8BOS"));
        command("A$=A$+\"!\":Z$=\"last\"\r","Ready");
        offset=command("PRINT A$;Z$\r","Ready"); CHECK(strstr(serial+offset,"JRE8BOS!last\r\n"));
        offset=command("SAVE \"STRCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("LOAD \"MISSING.BAS\"\r","Ready");
        offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"JRE8BOS!\r\n"));
        command("A$=\"abcdefghijklmnop\":B$=A$+A$:C$=B$+B$:D$=C$+C$\r","Ready");
        offset=command("E$=D$+C$+B$+A$+\"12345678\"+\"1234\"+\"12\"+\"1\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT E$\r","Ready"); CHECK(strstr(serial+offset,"123456781234121\r\n"));
        offset=command("E$=E$+\"x\"\r","Ready"); CHECK(strstr(serial+offset,"String too long"));
        offset=command("PRINT E$\r","Ready"); CHECK(strstr(serial+offset,"123456781234121\r\n"));
        offset=command("A$=123\r","Ready"); CHECK(strstr(serial+offset,"Type mismatch"));
        offset=command("A=\"bad\"\r","Ready"); CHECK(strstr(serial+offset,"Type mismatch"));
        command("NEW\r","Ready");
        offset=command("PRINT \"EMPTY=\";A$;Z$;\":END\"\r","Ready"); CHECK(strstr(serial+offset,"EMPTY=:END\r\n"));
        command("LOAD \"STRCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!"));
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!"));
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\STRINGS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!"));
        offset=command("BASIC BASIC\\STRINGS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!"));
        goto finished;
    }
    if(!strcmp(test,"arrays")) {
        command("LOAD \"BASIC\\ARRAYS.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"ARRAY SUM=21") &&
            strstr(serial+offset,"ENDS=1,6") && strstr(serial+offset,"SCALAR A=99"));
        command("INPUT \"LAST\";A(5)\r","LAST? "); command("9\r","Ready");
        offset=command("SAVE \"ARRCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT A(5)\r","Ready"); CHECK(strstr(serial+offset,"9\r\n"));
        command("NEW\r","Ready"); offset=command("PRINT A(0)\r","Ready"); CHECK(strstr(serial+offset,"Array not dimensioned"));
        command("DIM B(16382)\r","Ready");
        offset=command("B(8190)=-32768:B(8191)=32767:B(16382)=-123\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT B(0);B(8190);B(8191);B(16382)\r","Ready"); CHECK(strstr(serial+offset,"0-3276832767-123\r\n"));
        offset=command("B(-1)=0\r","Ready"); CHECK(strstr(serial+offset,"Subscript out of range"));
        offset=command("B(16383)=0\r","Ready"); CHECK(strstr(serial+offset,"Subscript out of range"));
        offset=command("DIM B(0)\r","Ready"); CHECK(strstr(serial+offset,"Array already dimensioned"));
        offset=command("DIM C(0)\r","Ready"); CHECK(strstr(serial+offset,"Out of memory"));
        offset=command("PRINT B(16382)\r","Ready"); CHECK(strstr(serial+offset,"-123\r\n"));
        command("BYE\r","A:\\>");
        offset=command("BASIC ARRCOPY.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ARRAY SUM=21"));
        offset=command("BASIC BASIC\\ARRAYS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ARRAY SUM=21"));
        offset=command("BASIC BASIC\\ARRAYS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ARRAY SUM=21"));
        goto finished;
    }
    if(!strncmp(test,"flow",4)) {
        offset=command("LOAD \"BASIC\\FLOW.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset,"TOTAL=36") && strstr(serial+offset,"SUBROUTINE RETURNED") &&
            strstr(serial+offset,"FLOW COMPLETE") && !strstr(serial+offset,"SKIP FAILED"));
        command("SAVE \"FLOWCOPY.BAS\"\r","Ready"); command("NEW\r","Ready");
        command("LOAD \"FLOWCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"TOTAL=36") && strstr(serial+offset,"FLOW COMPLETE"));
        command("NEW\r","Ready"); command("10 GOSUB 10\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Control stack full in 10"));
        command("NEW\r","Ready"); command("10 RETURN\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"RETURN without GOSUB in 10"));
        command("NEW\r","Ready"); command("10 FOR I=32767 TO 32767:NEXT I\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error in 10"));
        command("NEW\r","Ready"); command("10 FOR I=2 TO 1:PRINT 9\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"FOR/NEXT error in 10"));
        command("LOAD \"FLOWBANK.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"6\r\n"));
        command("LOAD \"FLOWZERO.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"88\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"writer-",7)) {
        command("10 PRINT 42\r","Ready"); command("A=17\r","Ready");
        offset=command("SAVE \"FAIL.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset,"17\r\n"));
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"42\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    command("30 PRINT A\r","Ready"); command("10 A=2\r","Ready"); command("20 A=A*7\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"14\r\n"));
    command("LOAD \"COUNT.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 1") && strstr(serial+offset,"COUNT 5"));
    command("LOAD \"BAD.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 5"));
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset,"6\r\n"));
    command("NEW\r","Ready"); command("LOAD \"COUNT2.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 5"));
    command("NEW\r","Ready"); command("10 PRINT 21\r","Ready"); command("20 END\r","Ready");
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("NEW\r","Ready"); command("LOAD \"COUNT2.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"21\r\n") && !strstr(serial+offset,"COUNT 5"));
    offset=command("SAVE \"MISSING\\FAIL.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"21\r\n"));
    offset=command("SAVE \"\\os\\bAsIc.oVl\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    offset=command("SAVE \"\\OS\\FWRITE.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    offset=command("SAVE \"\\OS\\BASIC.COM\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    command("NEW\r","Ready"); offset=command("SAVE \"EMPTY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("LOAD \"COUNT2.BAS\"\r","Ready"); command("LOAD \"EMPTY.BAS\"\r","Ready");
    offset=command("LIST\r","Ready"); CHECK(!strstr(serial+offset,"10 PRINT"));
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("LOAD \"COUNT.BAS\"\r","Ready"); command("LOAD \"COUNT2.BAS\"\r","Ready");
    offset=command("LIST\r","Ready"); CHECK(!strstr(serial+offset,"COUNT"));
    command("LED 1,1\r","Ready"); CHECK(machine->uart.mcr&4);
    command("LED 1,0\r","Ready"); CHECK(!(machine->uart.mcr&4));
    offset=command("PRINT (((1+2)*3))\r","Ready"); CHECK(strstr(serial+offset,"9\r\n"));
    offset=command("PRINT -32768/-1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
    command("NEW\r","Ready"); command("10 GOTO 10\r","Ready");
    offset=used;
    { const uint8_t run[]={'R','U','N','\r'},stop=3; unsigned int i;
      for(i=0;i<sizeof run;++i) {
          CHECK(emu_uart_queue_input(&machine->uart,run+i,1,machine->now)==EMU_OK); cycles(200000);
      }
      CHECK(emu_uart_queue_input(&machine->uart,&stop,1,machine->now)==EMU_OK); }
    wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break in 10"));
    command("LOAD \"LARGE.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"BANKED PROGRAM OK"));
    command("5 PRINT 123\r","Ready"); command("10000 PRINT 456\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"123\r\n") && strstr(serial+offset,"456\r\n"));
    offset=command("SAVE \"BIGCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("NEW\r","Ready"); command("LOAD \"BIGCOPY.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"456\r\n"));
    command("LOAD \"LATEBAD.BAS\"\r","Ready"); command("LOAD \"TOOBIG.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"456\r\n"));
    command("5\r","Ready"); command("10000\r","Ready"); command("10010\r","Ready");
    command("20000 PRINT 789\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"789\r\n"));
    offset=command("LOAD \"MAX.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"321\r\n"));
    offset=command("SAVE \"MAXCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("NEW\r","Ready"); command("LOAD \"MAXCOPY.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"321\r\n"));
    offset=command("LOAD \"OVERMAX.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"? "));
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"321\r\n"));
    command("BYE\r","A:\\>");
    command("ECHO HELLO >ECHO.TXT\r","A:\\>"); command("ECHO WORLD >>ECHO.TXT\r","A:\\>");
    offset=command("TYPE ECHO.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"HELLO\r\nWORLD\r\n"));
    offset=command("BASIC COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5"));
    offset=command("BASIC COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5"));
    offset=command("BASIC COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5"));
    CHECK(!strstr(serial,"? Syntax error in"));
finished:
    printf("PASS: %s BASIC %s: SAVE/LOAD or overlay recovery at 10 MHz\n",argv[1],test);
    emu_runner_destroy(&runner); emu_machine_destroy(machine); free(machine); return 0;
}
