/* Run the shipping observer by bare, cached and qualified names, then
 * DIR. Uses the existing CPU, OS, UART and VERA without fixture replacement. */
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while(0)
static emu_machine *m;
static emu_runner r;
static char serial[131072];
static unsigned used;
static void output(void *context,emu_tick tick,uint8_t value) {
    (void)context; (void)tick; CHECK(used+1<sizeof serial); serial[used++]=(char)value; serial[used]=0;
}
static void cycles(uint64_t count) { CHECK(emu_runner_cycles(&r,count)==EMU_OK); }
static void wait_text(unsigned start,const char *text) {
    uint64_t begin=r.cycles;
    while(!strstr(serial+start,text) && r.cycles-begin<UINT64_C(150000000)) cycles(10000);
    if(!strstr(serial+start,text)) fprintf(stderr,"Missing %s; PC=%04X\n%s\n",text,emu_cpu_inspect(r.cpu).pc,serial+start);
    CHECK(strstr(serial+start,text));
}
static unsigned command(const char *text) {
    unsigned start=used;
    for(unsigned i=0;text[i];++i) {
        CHECK(emu_uart_queue_input(&m->uart,(const uint8_t*)text+i,1,m->now)==EMU_OK);
        cycles(200000);
    }
    wait_text(start,"A:\\>");
    return start;
}
int main(int argc,char **argv) {
    char path[2048]; CHECK(argc==5 || argc==6);
    m=malloc(sizeof *m); CHECK(m); emu_machine_init(m,emu_board_find(argv[1]));
    if(argc==6) {
        CHECK(!strcmp(argv[5],"rev4") || !strcmp(argv[5],"r48.156.1") || !strcmp(argv[5],"installed"));
        CHECK(emu_vera_set_profile(&m->vera,!strcmp(argv[5],"rev4")?EMU_VERA_REV4:
            !strcmp(argv[5],"installed") && m->board->id==EMU_Z80?EMU_VERA_R48_Z80:EMU_VERA_R48)==EMU_OK);
    }
    CHECK(emu_rom_load(m,argv[2])==EMU_OK && emu_sd_open(&m->vera.card,argv[3])==EMU_OK);
    m->uart.output=output; CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
    wait_text(0,"A:\\>");
    for(unsigned attempt=1;attempt<=2;++attempt) {
        unsigned start=command("VERACOMP\r");
        CHECK(strstr(serial+start,"VERACOMP1 BEGIN") && strstr(serial+start,"VERACOMP1 END "));
        CHECK(!strstr(serial+start,"SPI selected") && !strstr(serial+start,"SPI busy"));
        snprintf(path,sizeof path,"%s/report-%u.txt",argv[4],attempt);
        FILE *file=fopen(path,"wbx"); CHECK(file);
        CHECK(fwrite(serial+start,1,used-start,file)==used-start && !fclose(file));
    }
    unsigned start=command("DIAG/VERACOMP\r");
    CHECK(strstr(serial+start,"VERACOMP1 BEGIN") && strstr(serial+start,"VERACOMP1 END "));
    start=command("DIR\r"); CHECK(strstr(serial+start," entries"));
    CHECK(!m->vera.card.writes && !m->uart.overrun && m->uart.dll==3 && !m->uart.dlm);
    printf("PASS: %s DIAG VERACOMP twice, cached and qualified launch, restored DIR and unchanged base image\n",argv[1]);
    emu_runner_destroy(&r); emu_machine_destroy(m); free(m); return 0;
}
