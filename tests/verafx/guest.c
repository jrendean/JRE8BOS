#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n%s\n",__FILE__,__LINE__,#x,serial);exit(1); } } while(0)
static emu_machine *m;static emu_runner r;
static char serial[65536];static unsigned used;
static void output(void *context,emu_tick tick,uint8_t value) {
    (void)context;(void)tick;CHECK(used+1<sizeof serial);serial[used++]=(char)value;serial[used]=0;
}
static void cycles(uint64_t count) { CHECK(emu_runner_cycles(&r,count)==EMU_OK); }
static void wait_prompt(unsigned start) {
    uint64_t begin=r.cycles;
    while(!strstr(serial+start,"A:\\>") && r.cycles-begin<UINT64_C(150000000)) cycles(10000);
    CHECK(strstr(serial+start,"A:\\>"));
}
static unsigned command(const char *text) {
    unsigned start=used;
    for(unsigned i=0;text[i];++i) { CHECK(emu_uart_queue_input(&m->uart,(const uint8_t*)text+i,1,m->now)==EMU_OK);cycles(200000); }
    wait_prompt(start);return start;
}
int main(int argc,char **argv) {
    CHECK(argc==5 || argc==7);m=malloc(sizeof *m);CHECK(m);emu_machine_init(m,emu_board_find(argv[1]));
    CHECK(emu_vera_set_profile(&m->vera,m->board->id==EMU_Z80?EMU_VERA_R48_Z80:EMU_VERA_R48)==EMU_OK);
    CHECK(emu_rom_load(m,argv[2])==EMU_OK && emu_sd_open(&m->vera.card,argv[3])==EMU_OK);
    m->uart.output=output;CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);wait_prompt(0);
    if(argc==7) {
        uint8_t bytes[0x1800];FILE *binary=fopen(argv[5],"rb");CHECK(binary && m->board->id==EMU_Z80);
        size_t count=fread(bytes,1,sizeof bytes,binary);CHECK(count && count<sizeof bytes && fgetc(binary)==EOF && !fclose(binary));
        for(unsigned i=0;i<count;++i) { emu_bus_access access={m->now,0x6000+i,EMU_MEMORY,EMU_WRITE,bytes[i]};CHECK(emu_machine_access(m,&access)==EMU_OK); }
    }
    for(unsigned i=0;i<64;++i) m->vera.vram[0x1f000+i]=(uint8_t)(i*37+13);
    for(unsigned attempt=0;attempt<2;++attempt) {
        char launch[64];snprintf(launch,sizeof launch,argc==7?"DEBUG RUN $%s\r":"VERAFX\r",argc==7?argv[6]:"");
        unsigned start=command(launch);
        CHECK(strstr(serial+start,m->board->id==EMU_Z80?
            "VERAFX2 30 9C 01 12 34 56 78 1E 3E 5E 7E EE 20 EE 04 A7 FA FF FF FF FA FF FF FF FA FF FF FF FE FF 03 00 READ 00 00 RESTORED":
            "VERAFX2 30 9C 01 12 34 56 78 1E 3E 5E 7E EE 20 EE 04 A7 FA FF FF FF F4 FF FF FF FA FF FF FF A1 A2 A3 A4 READ 01 01 RESTORED"));
        for(unsigned i=0;i<64;++i) CHECK(m->vera.vram[0x1f000+i]==(uint8_t)(i*37+13));
        CHECK(!m->vera.fx.control && !m->vera.fx.cache && !m->vera.fx.accumulator);
    }
    unsigned start=command("DIR\r");CHECK(strstr(serial+start," entries"));
    CHECK(!m->vera.card.writes && !m->uart.overrun);
    FILE *file=fopen(argv[4],"wbx");CHECK(file && fwrite(serial,1,used,file)==used && !fclose(file));
    printf("PASS: %s actual VERAFX twice, 29 observed result bytes, scratch restoration, cached launch and DIR\n",argv[1]);
    emu_runner_destroy(&r);emu_machine_destroy(m);free(m);return 0;
}
