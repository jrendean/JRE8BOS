#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static emu_machine* machine;
static emu_runner runner;
static char serial[262144];
static unsigned int used;
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"FAIL %u: %s\n%s\n",__LINE__,#c,serial); exit(1); } } while(0)
static void output(void* context,emu_tick tick,uint8_t data) {
    (void)context; (void)tick; CHECK(used+1<sizeof serial); serial[used++]=(char)data;
}
static void cycles(uint64_t n) { CHECK(emu_runner_cycles(&runner,n)==EMU_OK); }
static void wait(unsigned int offset,const char* text) {
    uint64_t start=runner.cycles;
    while(!strstr(serial+offset,text) && runner.cycles-start<UINT64_C(1200000000)) cycles(50000);
    if(!strstr(serial+offset,text)) fprintf(stderr,"Waiting for: %s\n",text);
    CHECK(strstr(serial+offset,text));
    while(machine->uart.tx_busy || machine->uart.tx_count) cycles(1000);
}
static void send(const char* text) {
    for(;*text;++text) {
        uint64_t start=runner.cycles;
        uint8_t c=(uint8_t)*text;
        CHECK(emu_uart_queue_input(&machine->uart,&c,1,machine->now)==EMU_OK);
        while(machine->uart.input_count || machine->uart.rx_busy || machine->uart.rx_count) {
            CHECK(runner.cycles-start<UINT64_C(100000000)); cycles(1000);
        }
    }
}
static unsigned int command(const char* text,const char* prompt) {
    unsigned int offset=used; send(text); wait(offset,prompt); return offset;
}
static void editkeys(const char* text) {
    for(;*text;++text) { char key[2]={*text,0}; command(key,"\033[?25h"); }
}
static void footer(const char* text) {
    uint64_t start=runner.cycles; unsigned int i;
    for(;;) {
        for(i=0;text[i] && machine->vera.vram[23*256+i*2]==(uint8_t)text[i];++i) {}
        if(!text[i]) return;
        if(runner.cycles-start>=UINT64_C(10000000)) fprintf(stderr,"Expected footer: %s\\n",text);
        CHECK(runner.cycles-start<UINT64_C(10000000)); cycles(1000);
    }
}
static void cell(unsigned int at,unsigned char expected) {
    uint64_t start=runner.cycles;
    while(machine->vera.vram[at]!=expected) {
        CHECK(runner.cycles-start<UINT64_C(1200000000));cycles(50000);
    }
}
int main(int argc,char** argv) {
    unsigned int offset;
    CHECK(argc==5); machine=malloc(sizeof *machine); CHECK(machine);
    CHECK(emu_board_find(argv[1])); emu_machine_init(machine,emu_board_find(argv[1]));
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK); CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK); machine->uart.output=output;
    wait(0,"A:\\>");
    if(!strncmp(argv[4],"typing",6)) {
        const char* text="abcdefghijklmnop";
        uint64_t started; unsigned int bytes,i;
        command("VI NEW.BAS\r","\033[?25h"); command("i","\033[?25h");
        started=runner.cycles; bytes=used;
        for(i=0;text[i];++i) {
            char key[2]={text[i],0}; command(key,"\033[?25h");
            CHECK(machine->vera.vram[i*2]==(uint8_t)text[i]);
        }
        printf("TYPING %s: 16 chars, %llu cycles, %u serial bytes\n",argv[1],
               (unsigned long long)(runner.cycles-started),used-bytes); fflush(stdout);
        if(!strcmp(argv[4],"typing")) { CHECK(runner.cycles-started<UINT64_C(8000000)); CHECK(used-bytes<4096); }
        editkeys("\rSECOND");
        /* Synchronize all queued typing before checking the VERA rows. */
        command("\003","\033[?25h");
        CHECK(machine->vera.vram[256]=='S');
        editkeys("0i\b"); command("\003","\033[?25h");
        CHECK(machine->vera.vram[16*2]=='S' && machine->vera.vram[256]=='~');
        command("i","\033[?25h");
        for(i=0;i<80;++i) {
            char key[2]={(char)('0'+i%10),0}; command(key,"\033[?25h");
        }
        CHECK(machine->vera.vram[0]=='3'); /* Horizontal viewport starts at byte 19. */
        editkeys("\003g"); CHECK(machine->vera.vram[0]=='a');
        command(":q!\r","A:\\>");
    } else if(!strcmp(argv[4],"extended")) {
        command("VI EDIT.TXT\r","\033[?25h");
        editkeys("/TWO\rg2xu\"ayyG\"apu");
        editkeys(":saveas COPY.TXT");command("\r","Written");footer("Written");
        editkeys(":e BINARY.DAT");command("\r","Load failed; previous buffer retained");
        footer("Load failed; previous buffer retained");
        editkeys(":e SECOND.TXT");command("\r","New file");
        editkeys("iSECOND\003:bn\r");
        cell(0,'O');
        editkeys("2x:q\r");footer("Unsaved changes");
        editkeys(":bd!");command("\r","SECOND.TXT");CHECK(machine->vera.vram[0]=='S');
        editkeys(":w");command("\r","Written");footer("Written");command(":q\r","A:\\>");
        offset=command("TYPE COPY.TXT\r","A:\\>");CHECK(strstr(serial+offset,"ONE\r\nTWO\r\n"));
        offset=command("TYPE SECOND.TXT\r","A:\\>");CHECK(strstr(serial+offset,"SECOND"));
        offset=command("TYPE EDIT.TXT\r","A:\\>");CHECK(strstr(serial+offset,"ONE\r\r\nTWO\r\r\n"));
    } else if(!strcmp(argv[4],"library-missing")) {
        offset=command("VI EDIT.TXT\r","A:\\>");CHECK(strstr(serial+offset,"cannot load OS/ELIB.OVL"));
    } else if(!strcmp(argv[4],"catalog")) {
        command("BANK LOAD EDIT.TXT\r","A:\\>"); command("BANK LOAD EDIT.TXT\r","A:\\>");
        command("BANK LOAD EDIT.TXT\r","A:\\>");
        offset=command("VI EDIT.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"two object slots"));
        offset=command("TYPE @0\r","A:\\>"); CHECK(strstr(serial+offset,"ONE\r\r\nTWO\r\r\n"));
        command("BANK RELEASE 0\r","A:\\>"); command("BANK RELEASE 1\r","A:\\>"); command("BANK RELEASE 2\r","A:\\>");
    } else if(!strcmp(argv[4],"ui-corrupt")) {
        offset=command("VI EDIT.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"cannot load OS/VI.OVL"));
    } else if(!strcmp(argv[4],"writer-missing")) {
        command("VI EDIT.TXT\r","NORMAL ");
        CHECK(machine->vera.vram[0]=='O' && machine->vera.vram[2]=='N' && machine->vera.vram[4]=='E');
        offset=command("iX\003:wq\r","Save");
        footer("Save failed; buffer retained");
        CHECK(!strstr(serial+offset,"A:\\>"));
        command(":q\r","Unsaved"); footer("Unsaved changes"); command(":q!\r","A:\\>");
        offset=command("TYPE EDIT.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"ONE\r\r\nTWO\r\r\n"));
    } else {
        command("VI NEW.BAS\r","NORMAL ");
        command("i10 PRINT \"VI OK\"\r20 END\003:wq\r","A:\\>");
        CHECK(!machine->mmu.bank_enabled);
        offset=command("TYPE NEW.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"10 PRINT \"VI OK\"\r\n20 END"));
        offset=command("BASIC NEW.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"VI OK\r\n"));
        command("VI EDIT.TXT\r","NORMAL ");
        command("dd:q\r","Unsaved");
        footer("Unsaved changes");
        command(":w\r","Written");
        command(":q\r","A:\\>");
        offset=command("TYPE EDIT.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"TWO\r\n") && !strstr(serial+offset,"ONE"));
        command("VI EDIT.TXT\r","NORMAL "); command("iDISCARD\003:q!\r","A:\\>");
        offset=command("TYPE EDIT.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"DISCARD"));
        offset=command("VI BINARY.DAT\r","A:\\>"); CHECK(strstr(serial+offset,"Cannot load:"));
        offset=command("VI OVERMAX.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"Cannot load:"));
    }
    CHECK(!machine->mmu.bank_enabled);
    printf("PASS: %s VI %s: edit/save/quit, file safety and shell recovery\n",argv[1],argv[4]);
    emu_runner_destroy(&runner); emu_machine_destroy(machine); free(machine); return 0;
}
