/* Acceptance through the existing emulator, unchanged ROM/OS/SD/CPU models. */
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static emu_machine *machine;
static emu_runner runner;
static char serial[131072];
static unsigned int used;
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"FAIL %u: %s\n%s\n",__LINE__,#c,serial); exit(1); } } while(0)
static void output(void *context,emu_tick tick,uint8_t data)
{ (void)context; (void)tick; CHECK(used+1<sizeof serial); serial[used++]=(char)data; }
static void cycles(uint64_t n) { CHECK(emu_runner_cycles(&runner,n)==EMU_OK); }
static void wait(unsigned int offset,const char *text)
{
    uint64_t start=runner.cycles;
    while(!strstr(serial+offset,text) && runner.cycles-start<UINT64_C(1200000000)) cycles(50000);
    if(!strstr(serial+offset,text)) {
        emu_cpu_state state=emu_cpu_inspect(runner.cpu);
        fprintf(stderr,"Timeout after %llu cycles at PC %04X, bank %u enabled %u\n",
            (unsigned long long)(runner.cycles-start),state.pc,machine->mmu.bank,machine->mmu.bank_enabled);
    }
    CHECK(strstr(serial+offset,text)); cycles(500000);
}
static unsigned int command(const char *text,const char *prompt)
{
    unsigned int offset=used,i;
    for(i=0;text[i];++i) {
        CHECK(emu_uart_queue_input(&machine->uart,(const uint8_t *)text+i,1,machine->now)==EMU_OK);
        cycles(200000);
    }
    wait(offset,prompt); return offset;
}
int main(int argc,char **argv)
{
    unsigned int offset; const char* test=argc==5?argv[4]:"normal";
    CHECK(argc==4 || argc==5); machine=malloc(sizeof *machine); CHECK(machine);
    CHECK(emu_board_find(argv[1])); emu_machine_init(machine,emu_board_find(argv[1]));
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK);
    CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK); machine->uart.output=output;
    CHECK(!machine->vera_irq_connected && !machine->uart_irq_connected);
    wait(0,"A:\\>");
    offset=command("BNKTEST\r","A:\\>"); CHECK(strstr(serial+offset,"PASS BANK WRITE") && !machine->mmu.bank_enabled);
    if(!strncmp(test,"engine-",7)) {
        offset=command("BASIC\r","A:\\>"); CHECK(strstr(serial+offset,"cannot load OS\\BASIC.OVL"));
        goto finished;
    }
    command("BASIC\r","Ready");
    if(!strncmp(test,"io-",3)) {
        command("NEW\r","Ready"); command("10 READ A:PRINT A:END\r","Ready"); command("20 DATA 7\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"20 DATA 7"));
        offset=command("PRINT 9\r","Ready"); CHECK(strstr(serial+offset,"9\r\n"));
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
