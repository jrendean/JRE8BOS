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
    while(!strstr(serial+offset,text) && runner.cycles-start<UINT64_C(300000000)) cycles(50000);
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
    unsigned int offset;
    CHECK(argc==4); machine=malloc(sizeof *machine); CHECK(machine);
    CHECK(emu_board_find(argv[1])); emu_machine_init(machine,emu_board_find(argv[1]));
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK);
    CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK); machine->uart.output=output;
    CHECK(!machine->vera_irq_connected && !machine->uart_irq_connected);
    wait(0,"A:\\>"); command("BASIC\r","Ready");
    command("30 PRINT A\r","Ready"); command("10 A=2\r","Ready"); command("20 A=A*7\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"14\r\n"));
    command("LOAD \"COUNT.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 1") && strstr(serial+offset,"COUNT 5"));
    command("LOAD \"BAD.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 5"));
    command("LED 1,1\r","Ready"); CHECK(machine->uart.mcr&4);
    command("LED 1,0\r","Ready"); CHECK(!(machine->uart.mcr&4));
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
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
    command("NEW\r","Ready"); command("10 GOTO 10\r","Ready");
    offset=used;
    { const uint8_t run[]={'R','U','N','\r'},stop=3; unsigned int i;
      for(i=0;i<sizeof run;++i) {
          CHECK(emu_uart_queue_input(&machine->uart,run+i,1,machine->now)==EMU_OK); cycles(200000);
      }
      CHECK(emu_uart_queue_input(&machine->uart,&stop,1,machine->now)==EMU_OK); }
    wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break in 10"));
    command("BYE\r","A:\\>");
    offset=command("BASIC COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5"));
    CHECK(!strstr(serial,"? Syntax error in"));
    printf("PASS: %s BASIC direct/edit/run/load/failed-load preservation/LED/range/exit/file launch at 10 MHz\n",argv[1]);
    emu_runner_destroy(&runner); emu_machine_destroy(machine); free(machine); return 0;
}
