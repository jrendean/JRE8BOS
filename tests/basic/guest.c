/* Acceptance through the existing emulator, unchanged ROM/OS/SD/CPU models. */
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include "jre8emu/video.h"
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
#include "stack.h"
#include "adapter_timing.h"
static void cycles(uint64_t n) { CHECK(emu_runner_cycles(&runner,n)==EMU_OK); }
static void adapter(uint8_t type,uint8_t device,uint8_t lo,uint8_t hi) {
    if(machine->gpio.input_count==15) {
        emu_cpu_state state=emu_cpu_inspect(runner.cpu);
        fprintf(stderr,"Adapter queue full at PC %04X after %llu cycles\n",state.pc,(unsigned long long)runner.cycles);
    }
    CHECK(emu_gpio_queue_input(&machine->gpio,type|((uint32_t)device<<8)|((uint32_t)lo<<16)|((uint32_t)hi<<24))==EMU_OK);
    if(adapter_observe) {
        CHECK(adapter_time_count<16);
        adapter_queued[adapter_time_head]=runner.cycles;
        adapter_time_head=(unsigned char)((adapter_time_head+1)&15); ++adapter_time_count;
    }
}
#include "../common/guest_video.h"
static void frame(const char* path) {guest_frame(&machine->vera,path);}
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
    uint64_t mapped_reads=prof_mapped_reads,mapped_writes=prof_mapped_writes;
    unsigned int offset=used,i; uint64_t started=runner.cycles,reads=machine->vera.card.reads; clock_t host_start=clock();
    if(!strncmp(text,"BASIC",5) && (text[5]=='\r' || text[5]==' ')) {
        if(stack_enabled) stack_armed=1;
        if(prof_enabled) prof_depth=prof_role=prof_sync=0;
        if(prof_enabled || stack_enabled) runner.trace=inspect_trace;
    }
    memcpy(attribution,prof_cycles,sizeof attribution); memcpy(calls,prof_calls,sizeof calls);
    prof_step_begin();
    for(i=0;text[i];++i) {
        send_byte((uint8_t)text[i]);
    }
    wait(offset,prompt);
    if(profile) { printf("STEP %.*s: cycles=%llu sd_reads=%llu host_s=%.3f\n",(int)strcspn(text,"\r\n"),text,
        (unsigned long long)(runner.cycles-started),(unsigned long long)(machine->vera.card.reads-reads),
        (double)(clock()-host_start)/CLOCKS_PER_SEC); fflush(stdout); }
    prof_report(attribution,calls,mapped_reads,mapped_writes);
    return offset;
}
static int glyph_matches(unsigned int x,unsigned int y,unsigned char c,unsigned char fg,unsigned char bg) {
    unsigned int row,pair; unsigned char bits,value;
    for(row=0;row<8;++row) {
        bits=machine->vera.vram[0xf000+c*8+row];
        for(pair=0;pair<4;++pair) {
            value=(unsigned char)(((bits&0x80?fg:bg)<<4)|(bits&0x40?fg:bg));
            if(machine->vera.vram[0x10000+(y*8+row)*160+x*4+pair]!=value) return 0; bits<<=2;
        }
    }
    return 1;
}
static void glyph(unsigned int x,unsigned int y,unsigned char c,unsigned char fg,unsigned char bg) {
    CHECK(glyph_matches(x,y,c,fg,bg));
}
static void wait_label(const char* text) {
    unsigned int last=(unsigned int)strlen(text)-1;
    uint64_t started=runner.cycles;
    while((machine->vera.regs[13]!=6 || !glyph_matches(2+last,12,(unsigned char)text[last],15,1)) &&
          runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
    glyph(2+last,12,(unsigned char)text[last],15,1); cycles(100000);
}
static void forget_label(const char* text) {
    unsigned int row,x=2+(unsigned int)strlen(text)-1;
    /* Require a fresh render, rather than accepting pixels from the last RUN. */
    for(row=0;row<8;++row) memset(machine->vera.vram+0x10000+(96+row)*160+x*4,0,4);
}
#include "../games/brickrun/guest.inc"
#include "../mod/guest.inc"
#include "../games/settings_guest.inc"
#include "../sieve/guest.inc"
int main(int argc,char **argv)
{
    unsigned int offset; const char* test=argc==5?argv[4]:"normal";
    profile=getenv("JRE8BOS_BASIC_TIMING")!=NULL || !strcmp(test,"benchmark");
    CHECK(argc==4 || argc==5); machine=malloc(sizeof *machine); CHECK(machine);
    CHECK(emu_board_find(argv[1])); emu_machine_init(machine,emu_board_find(argv[1]));
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK);
    /* No card deliberately exercises the ROM recovery monitor, not SYSTEM. */
    if(strcmp(test,"rom-monitor")) CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,!strcmp(test,"sieve") && getenv("JRE8BOS_SIEVE_HZ")?
        strtoull(getenv("JRE8BOS_SIEVE_HZ"),NULL,10):10000000)==EMU_OK); machine->uart.output=output;
    CHECK(!machine->vera_irq_connected && !machine->uart_irq_connected);
    basic_profile_init(argv[1]);
    stack_enabled=(unsigned char)(getenv("JRE8BOS_BASIC_STACK")!=NULL);
    if(!strcmp(test,"rom-monitor")) {
        wait(0,"\n> "); CHECK(strstr(serial,"Boot FAT:"));
        offset=command("  help   \r","\n> "); CHECK(strstr(serial+offset,"help - list ROM commands"));
        offset=command("unknown ignored\r","\n> "); CHECK(strstr(serial+offset,"Unknown command: unknown"));
        offset=command("   \r","\n> "); CHECK(!strstr(serial+offset,"Unknown command:"));
        offset=command("media init extra extra\r","\n> "); CHECK(strstr(serial+offset,"Usage: media init"));
        goto finished;
    }
    wait(0,"A:\\>");
    if(!strcmp(test,"shell-no-tab")) {
        offset=command("STA\tTUS\r","A:\\>");
        CHECK(strstr(serial+offset,"STATUS\r\nstatus $00"));
        goto finished;
    }
    if(!strcmp(test,"shell-complete")) {
        /* These are actual shell submissions. A returned suffix must traverse
         * the COM call gate, update the editable line and survive tokenization. */
        offset=command("BADNAME\r","A:\\>");CHECK(strstr(serial+offset,"Unknown: BADNAME"));
        offset=command("sta\t\r","A:\\>");CHECK(strstr(serial+offset,"staTUS \r\nstatus $01"));
        offset=command("ec\tmarker\r","A:\\>");CHECK(strstr(serial+offset,"\r\nmarker\r\n"));
        offset=command("ECHO A:/ga\tze\t\r","A:\\>");CHECK(strstr(serial+offset,"\r\nA:/gaMES/zeD.TXT\r\n"));
        offset=command("ECHO GAMES/BE\t\r","A:\\>");CHECK(strstr(serial+offset,"\r\nGAMES/BERRY\r\n"));
        offset=command("ECHO GAMES/B\t\r","A:\\>");CHECK(strstr(serial+offset,"\r\nGAMES/B\r\n"));
        offset=command("ECHO nonexistent\t\r","A:\\>");CHECK(strstr(serial+offset,"\r\nnonexistent\r\n"));
        offset=command("ECHO B:/GAMES/ZE\t\r","A:\\>");CHECK(strstr(serial+offset,"\r\nB:/GAMES/ZE\r\n"));
        offset=command("CD ga\t\r","A:\\GAMES>");
        offset=command("ec\tze\t\r","A:\\GAMES>");CHECK(strstr(serial+offset,"\r\nzeD.TXT\r\n"));
        offset=command("ECHO GUEST1\r","A:\\GAMES>");
        offset=command("PWD\r","A:\\GAMES>");
        offset=command("ec\033[A\r","A:\\GAMES>");CHECK(strstr(serial+offset,"\r\nGUEST1\r\n"));
        CHECK(!machine->mmu.bank_enabled);
        goto finished;
    }
    if(!strcmp(test,"bench-wide")) {
        offset=command("BENCH FILE BENCH.BIN 2\r","A:\\>");
        CHECK(strstr(serial+offset,"2 reps 158 reads 80000 bytes"));
        offset=command("BENCH BLOCK 65535 2\r","A:\\>");CHECK(strstr(serial+offset,"Usage:"));
        goto finished;
    }
    if(!strcmp(test,"cache-check")) {
        unsigned run;
        for(run=0;run<2;++run) {
            offset=command("BASIC BASIC/TESTS/CACHECHK.BAS\r","A:\\>");
            CHECK(strstr(serial+offset,"PASS: LANGUAGE AND FILE CACHE"));
            CHECK(strstr(serial+offset,"PASS: DEVICE AND GRAPHICS CACHE"));
            CHECK(strstr(serial+offset,"CACHE CHECK COMPLETE"));
            CHECK(!strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
            CHECK(!machine->mmu.bank_enabled && machine->vera.regs[13]==0x60);
        }
        goto finished;
    }
    if(!strcmp(test,"atom-check")) {
        offset=command("BASIC BASIC/TESTS/ATOMCHK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: ENGINE ATOMS, ARRAYS AND DEVICE FUNCTIONS"));
        CHECK(!strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strcmp(test,"brickrun-cache")) {
        unsigned i;
        command("CD GAMES\r","A:\\GAMES>");
        for(i=0;i<2;++i) {
            /* Bitmap VRAM survives returning to text: require a fresh title
             * paint before injecting motion into a cached launch. */
            machine->vera.vram[0x10000+224*160+22*4]=0;
            offset=command("BRICKRUN\r","BRICKRUN:");br_label(22,28,'N',12);
            adapter(0x30,5,0,24);cycles(1000000);
            CHECK(machine->vera.vram[0x1fc04]==72);
            send_byte(3);wait(offset,"A:\\GAMES>");
            CHECK(machine->vera.regs[13]==0x60 && !machine->mmu.bank_enabled);
        }
        goto finished;
    }
    if(!strcmp(test,"audit-frontends")) {
        static const char* const bad_drives[]={"TOUCH B:BAD.TXT\r","REN B:BAD.TXT X.TXT\r",
            "MKDIR B:BAD\r","RMDIR B:BAD\r","ECHO X >B:BAD.TXT\r"};
        unsigned i;
        offset=command("ECHO FRONTEND CHECK >AUDIT.TXT\r","A:\\>");CHECK(!strstr(serial+offset,"ECHO:"));
        offset=command("ECHO APPEND >>AUDIT.TXT\r","A:\\>");CHECK(!strstr(serial+offset,"ECHO:"));
        offset=command("DIR AUDIT.TXT\r","A:\\>");
        CHECK(strstr(serial+offset,"AUDIT.TXT") && strstr(serial+offset,"1 entries"));
        offset=command("MKDIR AUDITDIR\r","A:\\>");CHECK(!strstr(serial+offset,"MKDIR:"));
        command("CD AUDITDIR\r","A:\\AUDITDIR>");
        offset=command("ATTRIB /AUDIT.TXT\r","A:\\AUDITDIR>");
        CHECK(strstr(serial+offset,"----A AUDIT.TXT") && !strstr(serial+offset,"ATTRIB:"));
        command("CD /\r","A:\\>");
        offset=command("REN AUDIT.TXT AUDIT2.TXT\r","A:\\>");CHECK(!strstr(serial+offset,"REN:"));
        offset=command("TYPE AUDIT2.TXT\r","A:\\>");
        CHECK(strstr(serial+offset,"FRONTEND CHECK") && strstr(serial+offset,"APPEND"));
        for(i=0;i<sizeof bad_drives/sizeof *bad_drives;++i) {
            offset=command(bad_drives[i],"A:\\>");CHECK(strstr(serial+offset,"bad drive"));
        }
        offset=command("DATE /SQW 98304\r","A:\\>");
        CHECK(strstr(serial+offset,"Usage: date") && !strstr(serial+offset,"MFP square wave"));
        offset=command("DEBUG LOADHEX\r:\r","A:\\>");CHECK(strstr(serial+offset,"bad record header"));
        goto finished;
    }
    if(!strcmp(test,"audit-bank-load")) {
        unsigned i;
        for(i=0;i<23;++i) {offset=command("BANK ALLOC\r","A:\\>");CHECK(strstr(serial+offset,"Allocated bank"));}
        offset=command("BANK LOAD EXACT.BIN\r","A:\\>");
        CHECK(strstr(serial+offset,"16384 bytes object $00") && !strstr(serial+offset,"BANK LOAD:"));
        offset=command("BANK ODUMP 0 16368 16\r","A:\\>");
        CHECK(strstr(serial+offset,"A5 A5 A5 A5 A5 A5 A5 A5"));
        offset=command("BANK RELEASE 0\r","A:\\>");CHECK(strstr(serial+offset,"Release $00 ok"));
        goto finished;
    }
    if(!strcmp(test,"audit-palette")) {
        unsigned char expected[512]; FILE* palette=fopen("assets/vera/default_palette.bin","rb");
        CHECK(palette); CHECK(fread(expected,1,sizeof expected,palette)==sizeof expected); fclose(palette);
        CHECK(!memcmp(machine->vera.vram+0x1fa00,expected,sizeof expected));
        offset=command("VERA VRAM DUMP $1FBF0 16\r","A:\\>");
        CHECK(strstr(serial+offset,"3C 0F 01 02 03 04 04 06 06 08 08 0A 09 0C 0B 0F"));
        goto finished;
    }
    if(!strcmp(test,"audit-console")) {
        unsigned i; unsigned attr=0x1FC00+8;
        for(i=0;i<40;++i) send_byte(' ');
        cycles(1000000);
        CHECK((machine->vera.vram[attr+2]|(machine->vera.vram[attr+3]<<8))==44*8);
        offset=used; send_byte('\r'); wait(offset,"A:\\>"); goto finished;
    }
    if(!strcmp(test,"audit-bank-raw")) {
        unsigned i; uint8_t *bank=machine->ram+8*16384;
        uint8_t *saved=malloc(16384); CHECK(saved);
        for(i=0;i<16384;++i) bank[i]=(uint8_t)(0xA5+i*13+(i>>8));
        memcpy(saved,bank,16384);
        offset=command("BANK VERIFY 8 1\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS") && !strstr(serial+offset,"FAIL"));
        CHECK(!memcmp(bank,saved,16384));
        offset=command("BANK WRITE 8 1 0\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS") && !strstr(serial+offset,"FAIL"));
        CHECK(!memcmp(bank,saved,16384));
        offset=command("BANK DUMP 8 0 16\r","A:\\>");
        CHECK(strstr(serial+offset,"A5 B2 BF CC D9 E6 F3 00 0D 1A 27 34 41 4E 5B 68"));
        CHECK(!memcmp(bank,saved,16384));
        CHECK(!machine->mmu.bank_enabled); free(saved); goto finished;
    }
    if(!strcmp(test,"audit-utilities")) {
        /* Exercise the linked utilities, not just their C-level test fakes.
         * The harness provides a private disposable FAT image for each run. */
        offset=command("ECHO AUDIT OK >AUDIT.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"ECHO:"));
        offset=command("COPY AUDIT.TXT AUDITCP.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"COPY:"));
        command("ECHO OLD >AUDITCP.TXT\r","A:\\>");
        offset=command("COPY /Y AUDIT.TXT AUDITCP.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"COPY:"));
        offset=command("TYPE AUDITCP.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"AUDIT OK"));
        offset=command("COPY /Y AUDIT.TXT audit.txt\r","A:\\>"); CHECK(strstr(serial+offset,"exists"));
        offset=command("MOVE AUDITCP.TXT AUDITMV.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"MOVE:"));
        offset=command("TYPE AUDITMV.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"AUDIT OK"));
        offset=command("DIR AUDIT*.TXT\r","A:\\>");
        CHECK(strstr(serial+offset,"AUDIT.TXT") && strstr(serial+offset,"AUDITMV.TXT") && strstr(serial+offset,"2 entries"));
        offset=command("LABEL /V\r","A:\\>"); CHECK(strstr(serial+offset,"Total ") && strstr(serial+offset,"Free "));
        command("DEL AUDIT*.TXT\r","A:\\>");
        offset=command("DIR AUDIT*.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"AUDITMV.TXT"));
        goto finished;
    }
    if(!strcmp(test,"fat-mutation")) {
        offset=command("MKDIR FATCHK\r","A:\\>"); CHECK(!strstr(serial+offset,"MKDIR:"));
        offset=command("ECHO FAT OK >FATCHK/A.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"ECHO:"));
        offset=command("COPY FATCHK/A.TXT FATCHK/B.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"COPY:"));
        offset=command("REN FATCHK/B.TXT C.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"REN:"));
        offset=command("MOVE FATCHK/C.TXT FATCHK/D.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"MOVE:"));
        offset=command("TYPE FATCHK/D.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"FAT OK"));
        offset=command("DEL FATCHK/*.TXT\r","A:\\>"); CHECK(!strstr(serial+offset,"DEL:"));
        offset=command("RMDIR FATCHK\r","A:\\>"); CHECK(!strstr(serial+offset,"RMDIR:"));
        offset=command("DIR /A:D\r","A:\\>"); CHECK(!strstr(serial+offset,"FATCHK"));
        goto finished;
    }
    offset=command("BNKTEST\r","A:\\>"); CHECK(strstr(serial+offset,"PASS BANK WRITE") && !machine->mmu.bank_enabled);
    if(!strcmp(test,"audit-bank-api")) goto finished;
    if(!strcmp(test,"brickrun") || !strcmp(test,"brickrun-profile") || !strcmp(test,"brickrun-budget")) {
        test_brickrun(argv[1],(unsigned char)(!strcmp(test,"brickrun-budget")?2:!strcmp(test,"brickrun-profile")));goto finished;
    }
    if(!strcmp(test,"gamecfg")) {test_gamecfg();goto finished;}
    if(!strcmp(test,"modplay")) {test_modplay(argv[1]);goto finished;}
    if(!strcmp(test,"sieve")) {test_sieve(argv[1]);goto finished;}
    if(!strcmp(test,"c-game")) {
        unsigned int run,i; uint64_t started;
        for(run=0;run<2;++run) {
            offset=command("GAMES\\GAME GAMES\\VBITMAP.BIN\r","GAME: bitmap/sprite/input demo"); started=runner.cycles;
            while((machine->vera.regs[13]!=6 || machine->vera.vram[0x1fc06]!=12) && runner.cycles-started<UINT64_C(2000000000)) cycles(50000);
            CHECK(machine->vera.regs[13]==6 && machine->vera.vram[0x1fc06]==12);
            if(!run) adapter(0x12,0,'q',0); else send_byte(3);
            wait(offset,"GAME: returned to text console"); wait(offset,"A:\\>");
            CHECK(machine->vera.regs[13]==0x60 && !machine->vera.vram[0x1fc06]);
            for(i=0;i<64;++i) CHECK(machine->vera.vram[0x1f9c0+i]==0);
        }
        goto finished;
    }
    if(!strcmp(test,"c-text")) {
        command("GAMES\\TEXTDEMO\r","TEXTDEMO:"); wait_label("Q / ESC / CTRL-C: RETURN TO SHELL"); cycles(1000000);
        offset=used; adapter(0x12,0,'q',0); wait(offset,"A:\\>"); CHECK(machine->vera.regs[13]==0x60);
        command("GAMES\\TEXTDEMO\r","TEXTDEMO:");
        cycles(200000000); wait_label("Q / ESC / CTRL-C: RETURN TO SHELL");
        offset=used; send_byte(3); wait(offset,"A:\\>"); CHECK(machine->vera.regs[13]==0x60);
        goto finished;
    }
    if(!strncmp(test,"num-",4)) {
        offset=command("BASIC\r","A:\\>"); CHECK(strstr(serial+offset,"cannot load OS\\BASICNUM.OVL"));
        goto finished;
    }
    if(!strncmp(test,"engine-",7)) {
        offset=command("BASIC\r","A:\\>"); CHECK(strstr(serial+offset,"cannot load OS\\BASIC.OVL"));
        goto finished;
    }
    if(!strncmp(test,"ctl-",4)) {
        offset=command("BASIC\r","A:\\>"); CHECK(strstr(serial+offset,"cannot load OS\\BASICCTL.OVL"));
        goto finished;
    }
    command("BASIC\r","Ready");
    if(!strcmp(test,"gw-demo")) {
        const unsigned char* display=machine->gpio.lcd_ddram;
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\LEARN\\GWDEMO.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"\r\nANNA WINS!\r\n"));
        CHECK(!memcmp(display,"ANNA",4) && !memcmp(display+0x40,"SCORE 3",7));
        goto finished;
    }
    if(!strcmp(test,"gw-storage")) {
        command("10 DIM Points%(4):Message$=\"RESULT\"\r","Ready");
        command("20 Points%(4)=&HFF:PRINT Message$;Points%(4)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\nRESULT 255 \r\nReady"));
        offset=command("PRINT Message$;Points%(4)\r","Ready"); CHECK(strstr(serial+offset,"\r\nRESULT 255 \r\nReady"));
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\nRESULT 255 \r\nReady"));
        command("NEW\r","Ready");
        command("DIM Letters$(1),Costs%(1)\r","Ready");
        command("Letters$(1)=\"SUM\":Costs%(1)=&H20\r","Ready");
        offset=command("PRINT Letters$(1);Costs%(1)\r","Ready");
        CHECK(strstr(serial+offset,"\r\nSUM 32 \r\nReady"));
        command("BYE\r","A:\\>");goto finished;
    }
    if(!strcmp(test,"gw-bases")) {
        offset=command("? &h7fff;&H8000;&Hffff;&O177777;&377;100%\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 32767 -32768 -1 -1  255  100 \r\nReady"));
        offset=command("? \"&HFFFF\";&o10+&H0F\r","Ready");
        CHECK(strstr(serial+offset,"\r\n&HFFFF 23 \r\nReady"));
        command("10 DIM Scores%(2):Round%=1:Scores%(Round%)=&HF\r","Ready");
        command("20 SWAP Round%,Scores%(Round%):? Round%;Scores%(1)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\n 15  1 \r\nReady"));
        offset=command("? &H10000\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("? &O78\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("? &H\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("? Round%\r","Ready"); CHECK(strstr(serial+offset,"\r\n 15 \r\nReady"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-names")) {
        command("Score%=40:User.Name$=\"Beth\":score=12\r","Ready");
        offset=command("? user.name$;SCORE%+2;Score\r","Ready");
        CHECK(strstr(serial+offset,"\r\nBeth 42  12 \r\nReady"));
        command("10 Total%=0:Player$=\"SCORE%\"\r","Ready");
        command("20 FOR Index%=1 TO 4:Total%=Total%+Index%:NEXT Index%\r","Ready");
        command("30 PRINT Player$;Total% 'GW comment\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\nSCORE% 10 \r\nReady"));
        offset=command("? TOTAL%\r","Ready"); CHECK(strstr(serial+offset,"\r\n 10 \r\nReady"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"20 FOR Index%=1 TO 4:Total%=Total%+Index%:NEXT Index%"));
        CHECK(strstr(serial+offset,"30 PRINT Player$;Total% 'GW comment"));
        offset=command("LIST 20-29\r","Ready");
        CHECK(strstr(serial+offset,"20 FOR Index%=1 TO 4:Total%=Total%+Index%:NEXT Index%"));
        CHECK(!strstr(serial+offset,"10 Total%=") && !strstr(serial+offset,"30 PRINT Player$"));
        command("20 Total%=27\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\nSCORE% 27 \r\nReady"));
        command("SAVE \"NAMES.BAS\"\r","Ready");
        command("NEW\r","Ready"); command("LOAD \"NAMES.BAS\"\r","Ready");
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"20 Total%=27"));
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\nSCORE% 27 \r\nReady"));
        command("BYE\r","A:\\>"); command("BASIC NAMES.BAS\r","A:\\>");
        command("DEL NAMES.BAS\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-loops")) {
        command("10 N%=99\r","Ready");
        command("20 N%=N%+1:PRINT N%\r","Ready");
        offset=command("RUN 20\r","Ready"); CHECK(strstr(serial+offset,"\r\n 1 \r\nReady"));
        offset=command("RUN 15\r","Ready"); CHECK(strstr(serial+offset,"Missing line"));
        command("A=7:DIM M(0,0):M(0,0)=5:CLEAR\r","Ready");
        offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset,"\r\n 0 \r\nReady"));
        offset=command("PRINT M(0,0)\r","Ready"); CHECK(strstr(serial+offset,"Array not dimensioned"));
        command("NEW\r","Ready");
        command("10 S$=\"ABC\":A=0\r","Ready");
        command("20 WHILE LEN(S$)>0:ON LEN(S$) GOSUB 110,120,130\r","Ready");
        command("30 S$=RIGHT$(S$,LEN(S$)-1):WEND\r","Ready");
        command("40 WHILE 0:WHILE 1:PRINT 1/0:WEND:WEND\r","Ready");
        command("50 ON A-4 GOTO 60,70:END\r","Ready");
        command("60 PRINT \"BAD\":END\r","Ready");
        command("70 PRINT A:END\r","Ready");
        command("110 A=A+1:RETURN\r","Ready");
        command("120 A=A+2:RETURN\r","Ready");
        command("130 A=A+3:RETURN\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\n 6 \r\nReady"));
        command("10 ON 2 GOSUB 100,200:PRINT 0:END\r","Ready");
        command("20 PRINT \"TARGET\":END\r","Ready");
        command("100 RETURN\r","Ready"); command("200 RETURN 20\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\nTARGET\r\nReady"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"rtc")) {
        unsigned char* regs=machine->gpio.rtc.regs;
        regs[0]=0x80; regs[1]=0x37; regs[2]=0x21; regs[3]=0x29;
        regs[4]=0x29; regs[5]=0x22; regs[6]=0x24;
        offset=command("? date$;\" \";time$\r","Ready");
        CHECK(strstr(serial+offset,"\r\n02-29-2024 21:37:"));
        offset=command("A$=MID$(DATE$,4,2):B=LEN(TIME$):? A$;B\r","Ready");
        CHECK(strstr(serial+offset,"\r\n29 8 \r\nReady"));
        command("10 IF RIGHT$(DATE$,4)=\"2024\" THEN PRINT LEFT$(TIME$,5)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\n21:37\r\nReady"));
        offset=command("PRINT \"FIRST\":PRINT RIGHT$(DATE$,4)\r","Ready");
        CHECK(strstr(serial+offset,"\r\nFIRST\r\n2024\r\nReady"));
        regs[1]=0x38;
        offset=command("? LEFT$(TIME$,5)\r","Ready"); CHECK(strstr(serial+offset,"\r\n21:38\r\nReady"));
        regs[0]=0;
        offset=command("? TIME$\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("PRINT \"DATE$\"\r","Ready"); CHECK(strstr(serial+offset,"\r\nDATE$\r\nReady"));
        regs[0]=0x80;
        emu_rtc_power(&machine->gpio.rtc,false,false);
        offset=command("PRINT DATE$\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("? 2+3\r","Ready"); CHECK(strstr(serial+offset,"\r\n 5 \r\nReady"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"lcd")) {
        unsigned char* display=machine->gpio.lcd_ddram;
        command("A$=\"BASIC\":A=2\r","Ready");
        offset=command("LCD CLEAR:LCD PRINT A$+\"!\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        CHECK(!memcmp(display,"BASIC!",6));
        offset=command("LCD LOCATE 18,A-1:LCD PRINT -7\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        CHECK(!memcmp(display+0x40+18,"-7",2));
        command("LCD PRINT \"Go\":PRINT \"CONSOLE\"\r","Ready");
        CHECK(!memcmp(display+0x14,"Go",2) && !memcmp(display,"BASIC!",6));
        command("LCD LOCATE 19,3:LCD PRINT \"XY\"\r","Ready");
        CHECK(display[0x67]=='X' && display[0]=='Y' && display[1]=='A');
        offset=command("LCD LOCATE 20,0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("LCD LOCATE 0,-1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("LCD CLEAR extra\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("LCD PRINT 1/0\r","Ready"); CHECK(strstr(serial+offset,"Division by zero"));
        CHECK(display[0]=='Y' && display[0x67]=='X');
        command("LCD CLEAR\r","Ready"); CHECK(display[0]==' ' && display[0x67]==' ');
        command("BYE\r","A:\\>");goto finished;
    }
    if(!strcmp(test,"gw-integer")) {
        offset=command("? -7\\2;7\\-2;24\\4\\2;24\\2*3\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-3 -3  3  4 \r\nReady"));
        offset=command("PRINT 10 MOD 4;-10 mod 4;17 MOD 8\\2;12 MOD 5+6\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 2 -2  1  8 \r\nReady"));
        offset=command("PRINT -32768 MOD -1;-17 MOD 3;(9 MOD 5)*4\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 0 -2  16 \r\nReady"));
        command("10 A=LEN(\"TEST\") MOD 3:B=25\\A\r","Ready");
        command("20 IF B MOD 2 THEN ? A;B\r","Ready");
        offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 1  25 \r\nReady"));
        offset=command("A=3\\0\r","Ready");CHECK(strstr(serial+offset,"Division by zero"));
        offset=command("? 3 MOD 0\r","Ready");CHECK(strstr(serial+offset,"Division by zero"));
        offset=command("SAVE \"OS\\BASICNUM.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("SAVE \"OS\\BASICEXT.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-print")) {
        offset=command("? 1;-3;0\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 1 -3  0 \r\nReady"));
        offset=command("PRINT \"A\",\"B\"\r","Ready");
        CHECK(strstr(serial+offset,"\r\nA             B\r\nReady"));
        offset=command("?\"A\";:? \"B\",\"C\"\r","Ready");
        CHECK(strstr(serial+offset,"\r\nAB            C\r\nReady"));
        offset=command("PRINT \"12345678901234\",\"Z\"\r","Ready");
        CHECK(strstr(serial+offset,"\r\n12345678901234              Z\r\nReady"));
        offset=command("PRINT -32768\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-32768 \r\nReady"));
        command("BYE\r","A:\\>");goto finished;
    }
    if(!strcmp(test,"gw-source")) {
        offset=command("? \"A:\";LEFT$(\"BC\",1):? 4\r","Ready");
        CHECK(strstr(serial+offset,"\r\nA:B\r\n 4 \r\nReady"));
        command("10 IF 0 GOTO 40 ELSE ? \"NO\"\r","Ready");
        command("20 IF 1 GOTO 40\r","Ready");
        command("30 PRINT \"WRONG\"\r","Ready");
        command("40 ?\"YES\"\r","Ready");
        offset=command("RUN\r","Ready");CHECK(strstr(serial+offset,"\r\nNO\r\nYES\r\nReady"));
        offset=command("IF 1 GOTO PRINT 9\r","Ready");CHECK(strstr(serial+offset,"? Syntax error"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-steps")) {
        command("10 FOR F=-.5 TO .5 STEP .25:? F;:NEXT F:?\r","Ready");
        command("20 FOR X=.5 TO -.5 STEP -.5:? X;:NEXT X:?\r","Ready");
        command("30 FOR N=1 TO 0 STEP .25:? 99:NEXT N\r","Ready");
        command("32 Q=.125:WHILE Q:Q=0:PRINT 77:WEND\r","Ready");
        command("35 IF .1 THEN PRINT \"FRACTION TRUE\"\r","Ready");
        command("40 FOR R=.25 TO .5 STEP .25:FOR K%=1 TO 2:? R*K%;:NEXT K%:NEXT R:END\r","Ready");
        offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-.5 -.25  0  .25  .5 \r\n"));
        CHECK(strstr(serial+offset,"\r\n .5  0 -.5 \r\n"));
        CHECK(strstr(serial+offset," 77 ") && strstr(serial+offset,"FRACTION TRUE") && !strstr(serial+offset," 99 "));
        CHECK(strstr(serial+offset," .25  .5  .5  1 "));
        command("NEW\r","Ready");
        command("10 FOR I%=1 TO 2 STEP .25:NEXT I%\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error in 10"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-round")) {
        offset=command("? FIX(-2.75);INT(-2.75);INT(2.75);FIX(2.75)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-2 -3  2  2 \r\nReady"));
        offset=command("? INT(-.01);FIX(-.01);INT(32768.5);FIX(9000000)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-1  0  32768  9000000 \r\nReady"));
        offset=command("? CINT(1.5);CINT(2.5);CINT(-3.5);CSNG(3/2)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 2  2 -4  1.5 \r\nReady"));
        offset=command("? CINT(32768)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("10 T=INT(-3.25):S=FIX(-3.25):? T;S\r","Ready");
        command("20 IF INT(-.1) THEN ? FIX(-.6)+CINT(.75)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"-4 -3 \r\n 1 \r\nReady"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-convert")) {
        offset=command("? STR$(1.5);STR$(-.25);STR$(0)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 1.5-.25 0\r\nReady"));
        offset=command("? VAL(\"-1.75 units\");ABS(-2.25);SGN(-.25)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-1.75  2.25 -1 \r\nReady"));
        offset=command("A$=\"X\"+STR$(VAL(\"1.25\"))+\"Y\":? A$\r","Ready");
        CHECK(strstr(serial+offset,"\r\nX 1.25Y\r\nReady"));
        offset=command("? VAL(\"                               -1.25E2\")\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-125 \r\nReady"));
        command("10 A=VAL(\".125\"):B=ABS(-.5):C=SGN(-.4)\r","Ready");
        command("20 IF A+B=.625 THEN ? A;B;C\r","Ready");
        command("30 IF VAL(\".75\") THEN ? 123 ELSE ? 987\r","Ready");
        offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset," .125  .5 -1 ") && strstr(serial+offset," 123 ") && !strstr(serial+offset," 987 "));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-fields")) {
        offset=command("? 1.25E2;5e-1;3E+1;2!\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 125  .5  30  2 \r\nReady"));
        command("INPUT \"RATE\";Rate\r","RATE? ");
        offset=command("1+2\r","RATE? "); CHECK(strstr(serial+offset,"Redo from start"));
        command("-.875\r","Ready");
        offset=command("? Rate\r","Ready"); CHECK(strstr(serial+offset,"\r\n-.875 \r\nReady"));
        command("10 DIM V(1):READ V(0),V(1),I%,T$\r","Ready");
        command("20 ? V(0);V(1);I%;T$:END\r","Ready");
        command("30 DATA -1.25,5E-1,2.5,\"3.75\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\n-1.25  .5  2 3.75\r\nReady"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-cells")) {
        command("DIM A(1,2),B%(2),C!(2)\r","Ready");
        command("A(1,2)=1.25:C(1)=-.75:B%(2)=3.5\r","Ready");
        offset=command("? A(1,1);A(1,2);B%(2);C(1)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 0  1.25  4 -.75 \r\nReady"));
        offset=command("SWAP A(1,2),C(1):? A(1,2);C(1)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-.75  1.25 \r\nReady"));
        offset=command("SWAP B%(2),C(1)\r","Ready"); CHECK(strstr(serial+offset,"Type mismatch"));
        offset=command("B%(2)=32768\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("? B%(2);C(1)\r","Ready"); CHECK(strstr(serial+offset,"\r\n 4  1.25 \r\nReady"));
        command("NEW\r","Ready");
        command("DIM R(7643):R(7643)=.125\r","Ready");
        offset=command("DIM S(0)\r","Ready"); CHECK(strstr(serial+offset,"Out of memory"));
        offset=command("? R(7643)\r","Ready"); CHECK(strstr(serial+offset,"\r\n .125 \r\nReady"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-real")) {
        offset=command("? 7/2;-7/2;7\\2;1/3\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 3.5 -3.5  3  .3333333 \r\nReady"));
        offset=command("A=7/2:B=2*A:? A;B;(A+1)/3\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 3.5  7  1.5 \r\nReady"));
        offset=command("Rate!=7/2:Qty%=Rate!:? Qty%;Rate!\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 4  3.5 \r\nReady"));
        offset=command("X%=5/2:Y%=-7/2:? X%;Y%\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 2 -4 \r\nReady"));
        offset=command("? A>3;A<4;A=7/2;-A<-3;0=-1\r","Ready");
        CHECK(strstr(serial+offset,"\r\n-1 -1 -1 -1  0 \r\nReady"));
        offset=command("? 32767*2;(-7/2)\\2;8 MOD (3/2)\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 65534 -2  0 \r\nReady"));
        offset=command("? .5+1.25;1.5*2;-.25;2.5/5\r","Ready");
        CHECK(strstr(serial+offset,"\r\n 1.75  3 -.25  .5 \r\nReady"));
        offset=command("A=1/0\r","Ready"); CHECK(strstr(serial+offset,"Division by zero"));
        offset=command("Qty%=32767+1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("? A;Qty%\r","Ready"); CHECK(strstr(serial+offset,"\r\n 3.5  4 \r\nReady"));
        command("10 Cost=7/2:PRINT Cost:END\r","Ready");
        command("SAVE \"FRACT.BAS\"\r","Ready");
        command("NEW\r","Ready"); command("LOAD \"FRACT.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"\r\n 3.5 \r\nReady"));
        command("BYE\r","A:\\>"); command("DEL FRACT.BAS\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-baseline")) {
        static const struct {const char *line,*reply;} cases[]={
            {"10 PRINT 7/2", " 3.5 "},
            {"10 PRINT -7\\2", "-3 "},
            {"10 PRINT 10 MOD 4", " 2 "},
            {"10 PRINT \"A\",\"B\"", "A             B"},
            {"10 PRINT \"A\";\"B\"", "AB"},
            {"10 SCORE%=42:PRINT SCORE%", " 42 "},
            {"10 DIM A(2,3):A(2,3)=7:PRINT A(2,3)", " 7 "}
        };
        unsigned i;
        for(i=0;i<sizeof cases/sizeof cases[0];++i) {
            char line[80],expected[100];
            snprintf(line,sizeof line,"%s\r",cases[i].line);
            command(line,"Ready");
            offset=command("RUN\r","Ready");
            snprintf(expected,sizeof expected,"RUN\r\n%s\r\nReady",cases[i].reply);
            if(!strstr(serial+offset,expected)) fprintf(stderr,"Source: %s\n",cases[i].line);
            CHECK(strstr(serial+offset,expected));
            command("NEW\r","Ready");
        }
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"dev-",4)) {
        offset=command("POLL\r","Ready"); CHECK(strstr(serial+offset,"File error") && machine->vera.regs[13]==0x60);
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"loss-burst")) {
        command("10 PRINT \"LOSS BURST ACTIVE\"\r","Ready");
        command("20 POLL:IF MOUSE(0)=9 THEN 40\r","Ready");
        command("30 GOTO 20\r","Ready");
        command("40 PRINT MOUSE(0);\",\";MOUSE(3);\",\";MOUSE(4):END\r","Ready");
        offset=command("RUN\r","LOSS BURST ACTIVE");
        for(unsigned int i=0;i<4;++i) adapter(0x7f,0,1,0);
        adapter(0x30,5,9,0); adapter(0x31,5,2,0);
        wait(offset,"Ready"); CHECK(strstr(serial+offset," 9 , 2 , 1 \r\n"));
        puts("PASS: loss backlog drains and fresh motion survives with loss flag retained");
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"adapter-recovery")) {
        command("10 PRINT \"RECOVERY ACTIVE\"\r","Ready");
        command("20 POLL:IF MOUSE(4)=1 THEN 40\r","Ready");
        command("30 GOTO 20\r","Ready");
        command("40 PRINT \"LOSS REPORTED\"\r","Ready");
        command("50 POLL:IF MOUSE(0)=9 THEN 70\r","Ready");
        command("60 GOTO 50\r","Ready");
        command("70 PRINT \"INPUT RECOVERED\":END\r","Ready");
        offset=command("RUN\r","RECOVERY ACTIVE");
        for(unsigned int i=0;i<4;++i) adapter(0,0,0,0);
        wait(offset,"LOSS REPORTED"); cycles(20000000);
        if(getenv("JRE8BOS_BASIC_INPUT_TRACE")) {
            CHECK(strstr(serial,"BASIC input diagnostics"));
            CHECK(strstr(serial+offset,"BASIC input: invalid frame $00"));
            CHECK(!strstr(serial+offset,"BASIC input: adapter overflow"));
        }
        adapter(0x30,5,9,0); wait(offset,"INPUT RECOVERED"); wait(offset,"Ready");
        puts("PASS: four malformed frames report loss and recover without reboot");
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"transport")) {
        uint64_t started;
        command("10 GOTO 10\r","Ready"); send_byte('R'); send_byte('U'); send_byte('N'); send_byte('\r');
        cycles(2000000);
        adapter_timing_begin();
        runner.trace=adapter_trace;
        for(unsigned int i=0;i<4;++i) {
            started=runner.cycles; adapter(0x30,5,1,1);
            while(machine->gpio.input_count || machine->gpio.active || machine->gpio.latch) cycles(1000);
            printf("ADAPTER packet cycles=%llu\n",(unsigned long long)(runner.cycles-started));
        }
        printf("ADAPTER clock phases=%u minimum_cycles=%llu\n",adapter_phases,(unsigned long long)adapter_phase_min);
        CHECK(adapter_phases==4*63);
        CHECK(adapter_phase_min>=1200); /* 120 us at the test's 10 MHz. */
        adapter_observe=0;
        runner.trace=inspect_trace;
        offset=used; send_byte(3); wait(offset,"Ready"); command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"retention-overflow")) {
        /* INPUT captures events without POLL draining the retained ring.
         * Alternating buttons bypass motion coalescing on both CPUs. */
        command("INPUT A$\r","? ");
        for(unsigned int sample=0;sample<2050;++sample) {
            adapter(0x31,5,(uint8_t)(sample&1),0); cycles(125000);
        }
        cycles(20000000); command("x\r","Ready");
        offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"x\r\n"));
        offset=command("POLL:PRINT MOUSE(4);\",\";MOUSE(3)\r","Ready");
        CHECK(strstr(serial+offset," 1 , 1 \r\n"));
        /* Ready uses the console reader, which discards non-keyboard input.
         * Exercise recovery while the application owns input instead. */
        command("INPUT A$\r","? "); adapter(0x30,5,9,0); cycles(2000000);
        command("y\r","Ready");
        offset=command("POLL:PRINT MOUSE(0);\",\";MOUSE(4)\r","Ready");
        CHECK(strstr(serial+offset," 9 , 0 \r\n"));
        offset=command("INPUT A$\r","? "); adapter(0x12,0,3,0); wait(offset,"Ready");
        CHECK(strstr(serial+offset,"Break"));
        puts("PASS: retained queue overflow/wrap, fresh movement and INPUT cancellation");
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"controls") || !strcmp(test,"controls-steady") || !strcmp(test,"controls-long") || !strcmp(test,"controls-cold-long") || !strcmp(test,"controls-sustained")) {
        uint64_t started,reads;
        unsigned long polls;
        unsigned int burst=!strcmp(test,"controls-sustained")?3000:
            (!strcmp(test,"controls-long") || !strcmp(test,"controls-cold-long"))?600:200;
        char expected[80];
        command("LOAD \"BASIC\\DEMOS\\CONTROLS.BAS\"\r","Ready");
        adapter_timing_begin(); runner.trace=adapter_trace;
        started=runner.cycles; reads=machine->vera.card.reads;
        offset=command("RUN\r","CONTROLS: MOUSE AND SNES PORT 1");
        printf("CONTROLS first banner: cycles=%llu sd_reads=%llu\n",
            (unsigned long long)(runner.cycles-started),(unsigned long long)(machine->vera.card.reads-reads));
        if(!strcmp(test,"controls-steady") || !strcmp(test,"controls-long") || !strcmp(test,"controls-sustained")) {
            wait(offset,"REPORT KEEPS THE LAST NONZERO BUTTONS.");
            /* Separate sustained polling from input arriving during cold
             * overlay reads. The cold-start controls case remains unchanged. */
            cycles(40000000);
        }
        for(unsigned int sample=0;sample<burst;++sample) { adapter(0x30,5,1,1); cycles(125000); }
        cycles(20000000);
        adapter(0x30,5,12,4); adapter(0x31,5,1,0);
        cycles(20000000); adapter(0x12,0,' ',0);
        wait(offset,"(EXPECT 0)");
        snprintf(expected,sizeof expected,"MOUSE TOTAL X= %u  Y= %u  WHEEL= 0 ",burst+12,burst+4);
        CHECK(strstr(serial+offset,expected));
        CHECK(strstr(serial+offset,"LAST MOUSE BUTTONS= 1 "));
        CHECK(strstr(serial+offset,"INPUT LOSS SAMPLES= 0 "));
        offset=used; adapter(0x12,0,'r',0); wait(offset,"TOTALS AND LAST BUTTONS RESET");
        cycles(20000000);
        for(unsigned int sample=0;sample<200;++sample) { adapter(0x30,5,1,1); cycles(125000); }
        cycles(20000000); offset=used; adapter(0x12,0,' ',0); wait(offset,"(EXPECT 0)");
        CHECK(strstr(serial+offset,"MOUSE TOTAL X= 200  Y= 200  WHEEL= 0 "));
        CHECK(strstr(serial+offset,"INPUT LOSS SAMPLES= 0 "));
        CHECK(strstr(serial+offset,"POLLS="));
        polls=strtoul(strstr(serial+offset,"POLLS=")+6,0,10);
        offset=used;
        for(unsigned int sample=0;sample<200;++sample) { adapter(0x30,5,255,255); cycles(125000); }
        adapter(0x32,5,255,0); adapter(0x31,5,2,0);
        cycles(20000000); adapter(0x12,0,' ',0); wait(offset,"(EXPECT 0)");
        CHECK(strstr(serial+offset,"MOUSE TOTAL X= 0  Y= 0  WHEEL=-1 "));
        CHECK(strstr(serial+offset,"LAST MOUSE BUTTONS= 2 "));
        CHECK(strstr(serial+offset,"INPUT LOSS SAMPLES= 0 "));
        CHECK(!strstr(serial+offset,"MOVEMENT SAMPLES= 0 "));
        CHECK(strstr(serial+offset,"POLLS="));
        CHECK(strtoul(strstr(serial+offset,"POLLS=")+6,0,10)>polls);
        polls=strtoul(strstr(serial+offset,"POLLS=")+6,0,10);
        offset=used; adapter(0x12,0,' ',0); wait(offset,"(EXPECT 0)");
        CHECK(strstr(serial+offset,"MOUSE TOTAL X= 0  Y= 0  WHEEL=-1 "));
        CHECK(strstr(serial+offset,"POLLS="));
        CHECK(strtoul(strstr(serial+offset,"POLLS=")+6,0,10)>polls);
        printf("ADAPTER serviced=%u max_queue_wait_cycles=%llu minimum_phase_cycles=%llu\n",
            adapter_messages,(unsigned long long)adapter_wait_max,(unsigned long long)adapter_phase_min);
        CHECK(adapter_phase_min>=1200);
        adapter_observe=0; runner.trace=inspect_trace;
        printf("PASS: CONTROLS %s, signed movement, wheel/buttons: %u reports at 80 Hz\n",
            (!strcmp(test,"controls-steady") || !strcmp(test,"controls-long") || !strcmp(test,"controls-sustained"))?"steady polling without loss":"cold-start without loss",burst+400);
        adapter(0x12,0,'q',0); wait(offset,"Ready");
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"print-speed")) {
        uint64_t started,reads;
        command("PRINT 0\r","Ready");
        started=runner.cycles; reads=machine->vera.card.reads;
        offset=command("PRINT 1:PRINT 2:PRINT 3\r","Ready");
        CHECK(strstr(serial+offset," 1 \r\n 2 \r\n 3 \r\n"));
        printf("PRINT warm: cycles=%llu sd_reads=%llu\n",
            (unsigned long long)(runner.cycles-started),(unsigned long long)(machine->vera.card.reads-reads));
        if(!getenv("JRE8BOS_BASIC_BASELINE")) CHECK(machine->vera.card.reads==reads);
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"services")) {
        uint64_t started; unsigned int i; char frame_path[128];
        command("NEW\r","Ready");
        command("10 PRINT \"INPUT ACTIVE\"\r","Ready");
        command("20 POLL:IF STICK(1)=8 THEN 40\r","Ready");
        command("30 GOTO 20\r","Ready");
        command("40 PRINT STICK(1);\",\";STRIG(1);\",\";MOUSE(0);\",\";MOUSE(1)\r","Ready");
        command("45 PRINT MOUSE(2);\",\";MOUSE(3)\r","Ready");
        command("50 A$=INKEY$:IF A$=\"\" THEN 50\r","Ready");
        command("60 PRINT A$:END\r","Ready");
        offset=command("RUN\r","INPUT ACTIVE");
        adapter(0x20,1,0x81,1); adapter(0x30,5,20,246); adapter(0x32,5,255,0); adapter(0x31,5,5,0);
        wait(offset," 8 , 257 , 20 ,-10 "); wait(offset,"-1 , 5 "); adapter(0x12,0,'k',0);
        wait(offset,"Ready"); CHECK(strstr(serial+offset,"k\r\n"));
        puts("PASS: BASIC adapter SNES/mouse/wheel and INKEY$ input"); fflush(stdout);
        command("NEW\r","Ready");
        command("10 POLL:IF MOUSE(4)=0 THEN 10\r","Ready");
        command("20 PRINT STICK(1);MOUSE(3);MOUSE(4):END\r","Ready");
        offset=used; send_byte('R'); send_byte('U'); send_byte('N'); send_byte('\r');
        adapter(0x7f,0,1,0); wait(offset,"Ready"); CHECK(strstr(serial+offset," 0  0  1 \r\n"));
        puts("PASS: BASIC input loss clears held state"); fflush(stdout);
        offset=command("LOAD \"BASIC\\DEMOS\\MEDIA.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        puts("PASS: loaded BASIC media example"); fflush(stdout);
        offset=command("RUN\r","MEDIA: PRESS A KEY TO RETURN"); started=runner.cycles;
        while((machine->vera.regs[13]!=6 || machine->vera.vram[0x195ff]!=0x1c || (machine->vera.vram[0x13250]&0xf0)!=0xe0) &&
              runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
        CHECK(machine->vera.regs[13]==6 && machine->vera.vram[0x10000]==0xf1 &&
              machine->vera.vram[0x195ff]==0x1c && (machine->vera.vram[0x13250]&0xf0)==0xe0);
        cycles(500000); snprintf(frame_path,sizeof frame_path,"output/tests/basic/media-%s.bmp",argv[1]);
        frame(frame_path);
        puts("PASS: BASIC bitmap pixels, lines, circle and frame capture"); fflush(stdout);
        adapter(0x12,0,'x',0); wait(offset,"MEDIA COMPLETE"); wait(offset,"Ready");
        CHECK(machine->vera.regs[13]==0x60);
        for(i=0;i<64;++i) CHECK(machine->vera.vram[0x1f9c0+i]==0);
        offset=command("RUN\r","MEDIA: PRESS A KEY TO RETURN"); started=runner.cycles;
        while(machine->vera.regs[13]!=6 && runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
        CHECK(machine->vera.regs[13]==6); send_byte(3); wait(offset,"Ready");
        CHECK(strstr(serial+offset,"Break") && machine->vera.regs[13]==0x60);
        for(i=0;i<64;++i) CHECK(machine->vera.vram[0x1f9c0+i]==0);
        command("NEW\r","Ready"); command("10 SCREEN 1:INPUT A\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Unsupported") && machine->vera.regs[13]==0x60);
        command("NEW\r","Ready"); command("10 PRINT 7\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 7 \r\n"));
        offset=command("A=MOUSE(0)+STICK(1):PRINT A\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("A=MOUSE(5)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("FRAME MOUSE(0)+1\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"memory-context")) {
        command("30 PRINT \"THREE\"\r","Ready"); command("10 PRINT \"ONE\"\r","Ready");
        command("20 PRINT \"TWO\"\r","Ready"); command("  20 PRINT \"UPDATED\"\r","Ready"); command("30\r","Ready");
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"10 PRINT \"ONE\"\r\n20 PRINT \"UPDATED\""));
        command("SAVE \"CONTEXT.BAS\"\r","Ready"); command("NEW\r","Ready"); command("LOAD \"CONTEXT.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"ONE\r\nUPDATED\r\n"));
        command("BYE\r","A:\\>");
        offset=command("BASIC CONTEXT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ONE\r\nUPDATED\r\n"));
        offset=command("BASIC CONTEXT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ONE\r\nUPDATED\r\n"));
        for(unsigned int n=0;n<3;++n) {
            offset=command("BASIC CONTEXT.BAS EXTRA\r","A:\\>"); CHECK(strstr(serial+offset,"Usage: BASIC"));
        }
        offset=command("BASIC CONTEXT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"UPDATED\r\n"));
        goto finished;
    }
    if(!strcmp(test,"stack-stress")) {
        offset=command("PRINT (((1)))\r","Ready"); CHECK(strstr(serial+offset," 1 \r\n"));
        offset=command("PRINT LEFT$(RIGHT$(\"abcdef\",5),3)\r","Ready"); CHECK(strstr(serial+offset,"bcd\r\n"));
        command("DIM A(2),B$(0):B$(0)=\"abcdef\"\r","Ready");
        command("MID$(B$(0),2,3)=RIGHT$(B$(0),3)\r","Ready");
        command("10 GOSUB 100:END\r","Ready");
        for(unsigned int n=100;n<800;n+=100) { char line[64]; snprintf(line,sizeof line,"%u GOSUB %u:RETURN\r",n,n+100); command(line,"Ready"); }
        command("800 FOR A=1 TO 1:FOR B=1 TO 1:FOR C=1 TO 1:FOR D=1 TO 1\r","Ready");
        command("810 FOR E=1 TO 1:FOR F=1 TO 1:FOR G=1 TO 1:FOR H=1 TO 1\r","Ready");
        command("820 NEXT H:NEXT G:NEXT F:NEXT E:NEXT D:NEXT C:NEXT B:NEXT A:RETURN\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("SAVE \"STACK.BAS\"\r","Ready"); command("LOAD \"STACK.BAS\"\r","Ready");
        command("NEW\r","Ready"); command("10 INPUT A$\r","Ready"); offset=command("RUN\r","? ");
        command("stack input\r","Ready");
        offset=command("SCREEN 1:CLS 1:LINE 0,0,12,12:TEXT 2,2,\"STACK\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("SCREEN 1:PSET 320,0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("NEW\r","Ready"); command("10 GOTO 10\r","Ready");
        send_byte('R'); send_byte('U'); send_byte('N'); send_byte('\r'); cycles(2000000);
        offset=used; send_byte(3); wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"performance-device")) {
        command("10 SCREEN 1:CLS 1\r","Ready");
        command("20 FOR I=1 TO 2:COLOR 2:PSET 2,2:COLOR 3:PSET 3,2:NEXT I\r","Ready");
        command("30 SCREEN 0\r","Ready");
        puts("WORKLOAD device_cold");
        offset=command("RUN\r","Ready"); CHECK(!strstr(serial+offset,"? ") && machine->vera.vram[0x10141]==0x23);
        puts("WORKLOAD device_warm");
        offset=command("RUN\r","Ready"); CHECK(!strstr(serial+offset,"? ") && machine->vera.vram[0x10141]==0x23);
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"device-batch")) {
        uint64_t started;
        command("1 PRINT \"BATCH ACTIVE\"\r","Ready");
        command("5 DIM A(0):A(0)=5\r","Ready");
        command("10 SCREEN 1:CLS 1:COLOR 2:PSET 5,5:PSET 6,5\r","Ready");
        command("20 IF 1 THEN PSET 8,5,3:PSET 9,5,4 ELSE PSET 11,5,15\r","Ready");
        command("30 COLOR LEN(\"abc\"):PSET 10,5:COLOR A(0):PSET 12,5\r","Ready");
        command("40 LINE 1,8,7,8,6:CIRCLE 20,20,2,7:PALETTE 2,4095\r","Ready"); command("50 GOTO 50\r","Ready");
        offset=command("RUN\r","BATCH ACTIVE"); started=runner.cycles;
        while(machine->vera.vram[0x1fa04]!=255 && runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
        CHECK(machine->vera.vram[0x10322]==0x12 && machine->vera.vram[0x10323]==0x21);
        CHECK(machine->vera.vram[0x10324]==0x34 && machine->vera.vram[0x10325]==0x31 && machine->vera.vram[0x10326]==0x51);
        send_byte(3); wait(offset,"Ready"); CHECK(machine->vera.regs[13]==0x60);
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"sprites")) {
        unsigned char font[2048],palette[512]; unsigned int i; uint64_t started; char path[128];
        memcpy(font,machine->vera.vram+0xf000,sizeof font); memcpy(palette,machine->vera.vram+0x1fa00,sizeof palette);
        command("10 PRINT \"SPRITE ACTIVE\"\r","Ready");
        command("20 SCREEN 1:SPRLOAD \"TEST.SPR\"\r","Ready");
        command("30 SPRITE 123,112\r","Ready"); command("40 GOTO 40\r","Ready");
        offset=command("RUN\r","SPRITE ACTIVE"); started=runner.cycles;
        while((machine->vera.vram[0x1fc06]!=12 || machine->vera.vram[0x1fc02]!=123) && runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
        CHECK(machine->vera.vram[0x1fc00]==0x80 && machine->vera.vram[0x1fc01]==14 && machine->vera.vram[0x1fc02]==123 && machine->vera.vram[0x1fc07]==0x50);
        for(i=0;i<128;++i) CHECK(machine->vera.vram[0x1d000+i]==(unsigned char)(i^0x5a));
        send_byte(3); wait(offset,"Ready"); CHECK(machine->vera.regs[13]==0x60 && !machine->vera.vram[0x1fc06]);
        offset=command("POLL\r","Ready"); CHECK(!strstr(serial+offset,"Break"));
        for(i=0;i<3;++i) {
            offset=command(i==0?"SCREEN 1:SPRLOAD \"SHORT.SPR\"\r":i==1?"SCREEN 1:SPRLOAD \"LONG.SPR\"\r":"SCREEN 1:SPRLOAD \"MISSING.SPR\"\r","Ready");
            CHECK(strstr(serial+offset,"File error") && machine->vera.regs[13]==0x60 && !machine->vera.vram[0x1fc06]);
        }
        offset=command("SPRLOAD \"TEST.SPR\"\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("SCREEN 1:SPRITE 1,2\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("SCREEN 1:SPRLOAD \"TEST.SPR\":SPRITE 320,0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("NEW\r","Ready"); command("10 SCREEN 1:SPRLOAD \"TEST.SPR\"\r","Ready");
        command("20 FOR I=0 TO 7:SPRITE I*16,112:NEXT I\r","Ready");
        command("RUN\r","Ready"); command("RUN\r","Ready");
        command("LOAD \"BASIC/DEMOS/SPRITE.BAS\"\r","Ready"); offset=command("RUN\r","SPRITE: WAIT"); started=runner.cycles;
        while((machine->vera.vram[0x1fc06]!=12 || machine->vera.vram[0x1fc07]!=0x50) && runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
        CHECK(machine->vera.vram[0x1fc06]==12 && machine->vera.regs[13]==6);
        snprintf(path,sizeof path,"output/tests/basic/sprite-%s.bmp",argv[1]); frame(path);
        adapter(0x12,0,'q',0); wait(offset,"SPRITE COMPLETE"); wait(offset,"Ready");
        CHECK(machine->vera.regs[13]==0x60 && !machine->vera.vram[0x1fc06]);
        CHECK(!memcmp(font,machine->vera.vram+0xf000,sizeof font) && !memcmp(palette,machine->vera.vram+0x1fa00,sizeof palette));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"multi-sprites")) {
        unsigned int i; const unsigned char slots[4]={0,2,3,4};
        memset(machine->vera.vram+0x1fc28,0xa5,8);
        command("LOAD \"BASIC/DEMOS/SPRITES.BAS\"\r","Ready"); offset=command("RUN\r","SPRITES: WAIT");
        wait_label("Q: RETURN TO THE CONSOLE");
        for(i=0;i<4;++i) {
            CHECK(machine->vera.vram[0x1fc00+slots[i]*8]==0x80 && machine->vera.vram[0x1fc01+slots[i]*8]==14);
            CHECK(machine->vera.vram[0x1fc02+slots[i]*8]==40+i*64 && machine->vera.vram[0x1fc06+slots[i]*8]==12);
        }
        adapter(0x12,0,'q',0); wait(offset,"SPRITES COMPLETE"); wait(offset,"Ready");
        for(i=0;i<4;++i) CHECK(machine->vera.vram[0x1fc06+slots[i]*8]==0);
        for(i=0;i<8;++i) CHECK(machine->vera.vram[0x1fc28+i]==0xa5);
        forget_label("Q: RETURN TO THE CONSOLE");
        offset=command("RUN\r","SPRITES: WAIT"); wait_label("Q: RETURN TO THE CONSOLE");
        send_byte(3); wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break") && machine->vera.regs[13]==0x60);
        for(i=0;i<4;++i) CHECK(machine->vera.vram[0x1fc06+slots[i]*8]==0);
        offset=command("SCREEN 1:SPRLOAD \"GAMES/GAME.SPR\":SPRITE 1,2,1,4\r","Ready");
        CHECK(strstr(serial+offset,"Range/depth error") && machine->vera.regs[13]==0x60);
        offset=command("SCREEN 1:SPRLOAD \"GAMES/GAME.SPR\":SPRITE 1,2,1,-1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"graphics-print")) {
        unsigned char font[2048],palette[512]; unsigned int i; char path[128];
        memcpy(font,machine->vera.vram+0xf000,sizeof font);
        memcpy(palette,machine->vera.vram+0x1fa00,sizeof palette);
        offset=command("SCREEN 1:CLS 1:COLOR 14:LOCATE 2,3:PRINT \"A\";42,\"B\":PRINT \"C\"\r","Ready");
        CHECK(!strstr(serial+offset,"? ")); glyph(2,3,'A',14,1); glyph(3,3,' ',14,1);
        glyph(4,3,'4',14,1); glyph(5,3,'2',14,1); glyph(6,3,' ',14,1);
        glyph(13,3,' ',14,1); glyph(14,3,'B',14,1); glyph(0,4,'C',14,1);
        memset(machine->vera.vram+0x19600,0xa5,32);
        command("SCREEN 1:LOCATE 39,29:PRINT \"AZ\";\r","Ready"); glyph(39,29,'A',15,0);
        for(i=0;i<32;++i) CHECK(machine->vera.vram[0x19600+i]==0xa5);
        command("SCREEN 1:LOCATE 5,5:PRINT \"X\";:CLS 2:PRINT \"Y\";\r","Ready"); glyph(0,0,'Y',15,2);
        command("SCREEN 1:PRINT CHR$(0);CHR$(255);\r","Ready"); glyph(0,0,0,15,0); glyph(1,0,255,15,0);
        offset=command("SCREEN 1:LOCATE 40,0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error") && machine->vera.regs[13]==0x60);
        offset=command("SCREEN 1:LOCATE -1,0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error") && machine->vera.regs[13]==0x60);
        offset=command("LOCATE 0,0\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        command("LOAD \"BASIC/DEMOS/PRINTGFX.BAS\"\r","Ready"); offset=command("RUN\r","GRAPHICAL PRINT:");
        wait_label("Q: RETURN TO THE CONSOLE"); snprintf(path,sizeof path,"output/tests/basic/print-%s.bmp",argv[1]); frame(path);
        adapter(0x12,0,'q',0); wait(offset,"PRINT COMPLETE"); wait(offset,"Ready"); CHECK(machine->vera.regs[13]==0x60);
        forget_label("Q: RETURN TO THE CONSOLE");
        offset=command("RUN\r","GRAPHICAL PRINT:"); wait_label("Q: RETURN TO THE CONSOLE");
        send_byte(3); wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break") && machine->vera.regs[13]==0x60);
        CHECK(!memcmp(font,machine->vera.vram+0xf000,sizeof font) && !memcmp(palette,machine->vera.vram+0x1fa00,sizeof palette));
        offset=command("PRINT 7\r","Ready"); CHECK(strstr(serial+offset," 7 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"graphics-text")) {
        unsigned char font[2048],palette[512]; char path[128];
        memcpy(font,machine->vera.vram+0xf000,sizeof font);
        memcpy(palette,machine->vera.vram+0x1fa00,sizeof palette);
        offset=command("TEXT 0,0,\"A\"\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("SCREEN 1:CLS 1:TEXT 2,3,\"A\",15,1\r","Ready"); CHECK(!strstr(serial+offset,"? ")); glyph(2,3,'A',15,1);
        command("A$=\"BC\":SCREEN 1:TEXT 4,3,A$,14,1\r","Ready"); glyph(4,3,'B',14,1); glyph(5,3,'C',14,1);
        command("DIM B$(0):B$(0)=\"D\":SCREEN 1:TEXT 6,3,B$(0)\r","Ready"); glyph(6,3,'D',15,0);
        command("SCREEN 1:IF 0 THEN TEXT 7,3,\"X\" ELSE TEXT 7,3,\"E\",15,1\r","Ready"); glyph(7,3,'E',15,1);
        command("SCREEN 1:TEXT 39,29,\"AZ\",14,1\r","Ready"); glyph(39,29,'A',14,1);
        CHECK(!memcmp(font,machine->vera.vram+0xf000,sizeof font));
        CHECK(!memcmp(palette,machine->vera.vram+0x1fa00,sizeof palette));
        snprintf(path,sizeof path,"output/tests/basic/text-%s.bmp",argv[1]); frame(path);
        offset=command("SCREEN 1:TEXT 40,0,\"A\"\r","Ready");
        CHECK(strstr(serial+offset,"Range/depth error") && machine->vera.regs[13]==0x60);
        offset=command("SCREEN 1:TEXT -1,0,\"A\"\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,-1,\"A\"\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,30,\"A\"\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,0,\"A\",-1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,0,\"A\",16\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,0,\"A\",15,-1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,0,\"A\",15,16\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:TEXT 0,0,\"A\"+\"B\"\r","Ready"); CHECK(strstr(serial+offset,"Syntax error") && machine->vera.regs[13]==0x60);
        command("LOAD \"BASIC/DEMOS/TEXT.BAS\"\r","Ready"); offset=command("RUN\r","TEXT DEMO:");
        wait_label("Q: RETURN TO THE CONSOLE"); snprintf(path,sizeof path,"output/tests/basic/text-%s.bmp",argv[1]); frame(path);
        adapter(0x12,0,'q',0); wait(offset,"TEXT COMPLETE"); wait(offset,"Ready"); CHECK(machine->vera.regs[13]==0x60);
        offset=command("RUN\r","TEXT DEMO:"); cycles(200000000); send_byte(3); wait(offset,"Ready");
        CHECK(strstr(serial+offset,"Break") && machine->vera.regs[13]==0x60);
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"conditionals")) {
        offset=command("IF 0 THEN PRINT 1/0 ELSE PRINT 12\r","Ready");
        CHECK(strstr(serial+offset," 12 \r\n") && !strstr(serial+offset,"? "));
        offset=command("IF 1 THEN PRINT 10 ELSE PRINT 20\r","Ready"); CHECK(strstr(serial+offset," 10 \r\n"));
        offset=command("IF 1 THEN IF 0 THEN PRINT 1 ELSE PRINT 2 ELSE PRINT 3\r","Ready");
        CHECK(strstr(serial+offset," 2 \r\n") && !strstr(serial+offset,"? "));
        command("LOAD \"BASIC/TESTS/BRANCH.BAS\"\r","Ready"); offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset,"RETURN OK\r\nSKIP OK\r\nNEST OK\r\nSTRING OK\r\nFIRST\r\nSECOND\r\nBRANCH COMPLETE"));
        command("SAVE \"BRANCH.BAS\"\r","Ready");
        command("NEW\r","Ready"); command("LOAD \"BRANCH.BAS\"\r","Ready"); offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset,"BRANCH COMPLETE") && !strstr(serial+offset,"? "));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"screen-entry") || !strcmp(test,"clear-performance")) {
        unsigned int i; uint64_t started,reads;
        if(!strcmp(test,"screen-entry")) {
            memset(machine->vera.vram+0x10000,0xa5,38400);
            offset=command("SCREEN 1:SCREEN 0\r","SCREEN 1"); started=runner.cycles;
            while((machine->vera.regs[13]!=6 || machine->vera.regs[15]!=0x80) && runner.cycles-started<UINT64_C(1200000000)) cycles(1);
            CHECK(machine->vera.regs[13]==6 && machine->vera.regs[15]==0x80);
            for(i=0;i<38400;++i) CHECK(machine->vera.vram[0x10000+i]==0);
            wait(offset,"Ready");
        }
        started=runner.cycles; offset=command("SCREEN 1:CLS 1:SCREEN 0\r","Ready");
        CHECK(!strstr(serial+offset,"? "));
        printf("CLEAR cold cycles=%llu\n",(unsigned long long)(runner.cycles-started));
        started=runner.cycles; reads=machine->vera.card.reads;
        offset=command("SCREEN 1:CLS 1:SCREEN 0\r","Ready");
        CHECK(!strstr(serial+offset,"? ") && machine->vera.card.reads==reads);
        printf("CLEAR warm cycles=%llu\n",(unsigned long long)(runner.cycles-started));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"batch-script")) {
        command("LOAD \"BASIC/TESTS/BATCHCHK.BAS\"\r","Ready");
        offset=command("RUN\r","? "); CHECK(strstr(serial+offset,"PASS: STRING/MID$/COMPARISON"));
        offset=command("hello\r","Ready");
        CHECK(strstr(serial+offset,"PASS: STRING INPUT/PRINT") && strstr(serial+offset,"BATCH CHECK COMPLETE") && !strstr(serial+offset,"FAIL:"));
        command("RUN\r","? "); offset=command("wrong\r","Ready");
        CHECK(strstr(serial+offset,"FAIL: EXPECTED hello") && !strstr(serial+offset,"BATCH CHECK COMPLETE"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"performance-strings") || !strcmp(test,"string-commit")) {
        int profiling=!strcmp(test,"performance-strings");
        puts("WORKLOAD let_string");
        command("10 FOR I=1 TO 3:LET A$=A$+\"x\":NEXT I\r","Ready");
        command("20 LET MID$(A$,2,1)=\"Y\":PRINT A$\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"xYx\r\n") && !strstr(serial+offset,"? "));
        { uint64_t reads=machine->vera.card.reads; puts("WORKLOAD let_string_warm");
          offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"xYx\r\n") && machine->vera.card.reads==reads); }
        if(!profiling) {
            command("NEW\r","Ready");
            offset=command("lEt A$=\"abc\":lEt MID$(A$,LEN(\"x\")+1,1)=\"Y\":PRINT A$\r","Ready");
            CHECK(strstr(serial+offset,"aYc\r\n"));
            offset=command("LET A$=CHR$(256)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
            offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"aYc\r\n"));
            offset=command("LET A$=\"bad\" PRINT 99\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
            offset=command("PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"aYc\r\n"));
            command("10 IF 1 THEN LET A$=\"ok\" ELSE LET A$=\"bad\"\r","Ready");
            command("20 PRINT A$\r","Ready"); offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"ok\r\n"));
            offset=command("PRINT -32768<32767,32767>-32768,0=0\r","Ready"); CHECK(strstr(serial+offset,"-1            -1            -1 \r\n"));
        }
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"performance") || !strcmp(test,"performance-warm")) {
        int warm=!strcmp(test,"performance-warm");
        puts("WORKLOAD scalar");
        command("10 S=0:FOR I=1 TO 20:S=S+I:NEXT I:PRINT S\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 210 \r\n"));
        if(warm) { uint64_t reads=machine->vera.card.reads; puts("WORKLOAD scalar_warm");
            offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 210 \r\n") && machine->vera.card.reads==reads); }
        command("NEW\r","Ready"); puts("WORKLOAD array");
        command("10 DIM A(3):FOR I=0 TO 3:A(I)=I+1:NEXT I:PRINT A(3)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 4 \r\n"));
        if(warm) { uint64_t reads=machine->vera.card.reads; puts("WORKLOAD array_warm");
            offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 4 \r\n") && machine->vera.card.reads==reads); }
        command("NEW\r","Ready"); puts("WORKLOAD string");
        command("10 FOR I=1 TO 3:A$=A$+\"x\":NEXT I\r","Ready");
        command("20 MID$(A$,2,1)=\"Y\":PRINT A$\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"xYx\r\n"));
        if(warm) { uint64_t reads=machine->vera.card.reads; puts("WORKLOAD string_warm");
            offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"xYx\r\n") && machine->vera.card.reads==reads); }
        command("NEW\r","Ready"); puts("WORKLOAD functions");
        command("10 FOR I=1 TO 3:N=LEN(\"abc\"):NEXT I:PRINT N\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 3 \r\n"));
        if(warm) { uint64_t reads=machine->vera.card.reads; puts("WORKLOAD functions_warm");
            offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 3 \r\n") && machine->vera.card.reads==reads); }
        command("NEW\r","Ready"); puts("WORKLOAD print");
        offset=command("PRINT 1:PRINT 2:PRINT 3\r","Ready"); CHECK(strstr(serial+offset," 1 \r\n 2 \r\n 3 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"benchmark")) {
        offset=command("PRINT 1\r","Ready"); CHECK(strstr(serial+offset," 1 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"smoke")) {
        command("10 A=2\r","Ready"); command("20 PRINT A*3\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 6 \r\n"));
        offset=command("SAVE \"QUICK.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("NEW\r","Ready"); command("LOAD \"QUICK.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 6 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"io-",3)) {
        command("NEW\r","Ready"); command("10 READ A:PRINT A:END\r","Ready"); command("20 DATA 7\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("A=9\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("SAVE \"IOKEEP.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("BYE\r","A:\\>");
        offset=command("TYPE IOKEEP.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"20 DATA 7"));
        goto finished;
    }
    if(!strcmp(test,"io")) {
        command("INPUT \"NUMBER\";A%\r","NUMBER? ");
        offset=command("bad\r","NUMBER? "); CHECK(strstr(serial+offset,"Redo from start"));
        command("32768\r","NUMBER? "); command("-32768\r","Ready");
        offset=command("PRINT A%\r","Ready"); CHECK(strstr(serial+offset,"-32768 \r\n"));
        command("INPUT A\r","? "); offset=command("\003","Ready"); CHECK(strstr(serial+offset,"Break"));
        offset=command("SAVE \"OS\\BASICIO.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("BYE\r","A:\\>");
        command("BASIC BASIC\\LEARN\\INPUT.BAS\r","FIRST? "); command("3\r","SECOND? ");
        offset=command("4\r","A:\\>"); CHECK(strstr(serial+offset,"SUM= 7 "));
        offset=command("BASIC BASIC\\LEARN\\DATA.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"DATA SUM= 18 ") && strstr(serial+offset,"FIRST= 3 , SECOND=-2 "));
        offset=command("BASIC IOBANK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"-32768  32767 ") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strcmp(test,"effects") || !strcmp(test,"c-effects")) {
        unsigned int i,seen=0; uint64_t started; unsigned char volume,wave;
        int native=!strcmp(test,"c-effects");
        command("BYE\r","A:\\>");
        offset=command(native?"GAMES/SFXDEMO\r":"BASIC BASIC/TESTS/SFXCHK.BAS\r",native?"SFXDEMO: shared effects":"SHARED EFFECTS:");
        started=runner.cycles;
        while(!strstr(serial+offset,"A:\\>") && runner.cycles-started<UINT64_C(1200000000)) {
            cycles(10000); volume=machine->vera.vram[0x1f9c2]; wave=machine->vera.vram[0x1f9c3];
            if(volume==0xd8 && wave==63) seen|=1;
            if(volume==0xd8 && wave==0xc0) seen|=2;
            if(volume==0x58) seen|=4;
            if(volume==0x98) seen|=8;
        }
        CHECK(strstr(serial+offset,"A:\\>") && !strstr(serial+offset,"? ") && seen==15);
        CHECK(strstr(serial+offset,native?"SFXDEMO complete":"EFFECT CHECK COMPLETE"));
        for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
        offset=command(native?"GAMES/SFXDEMO\r":"BASIC BASIC/TESTS/SFXBRK.BAS\r",native?"SFXDEMO: shared effects":"REPEATED EFFECTS:");
        started=runner.cycles;
        while(!machine->vera.vram[0x1f9c2] && runner.cycles-started<UINT64_C(1200000000)) cycles(10000);
        CHECK(machine->vera.vram[0x1f9c2]); send_byte(3); wait(offset,"A:\\>");
        CHECK(strstr(serial+offset,native?"SFXDEMO stopped":"Break"));
        for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
        if(!native) {
            command("BASIC\r","Ready");
            offset=command("EFFECT 0,1:A=1/0\r","Ready"); CHECK(strstr(serial+offset,"Division by zero"));
            for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
            offset=command("EFFECT 0,1:FRAME 24\r","Ready"); CHECK(!strstr(serial+offset,"? "));
            offset=command("EFFECT 16,1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
            offset=command("EFFECT 0,0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
            offset=command("SCREEN 1:COLOR 7:CIRCLE 10,10,2:SCREEN 0\r","Ready"); CHECK(!strstr(serial+offset,"? "));
            CHECK((machine->vera.vram[0x10000+10*160+6]&0xf0)==0x70);
            offset=command("CIRCLE 10,10,2\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
            offset=command("SCREEN 1:CIRCLE 10,10,-1\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
            command("BYE\r","A:\\>");
        }
        goto finished;
    }
    if(!strcmp(test,"audio-fixtures")) {
        unsigned int i; uint64_t started;
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\AUDIOEND.BAS\r","A:\\>"); CHECK(!strstr(serial+offset,"? "));
        for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
        offset=command("BASIC BASIC\\TESTS\\AUDIOERR.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"Division by zero in 30"));
        for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
        offset=command("BASIC BASIC\\TESTS\\AUDIOBRK.BAS\r","PRESS CTRL-C DURING THE TONE"); started=runner.cycles;
        while(machine->vera.vram[0x1f9c2]!=0xd8 && runner.cycles-started<UINT64_C(1200000000)) cycles(50000);
        CHECK(machine->vera.vram[0x1f9c2]==0xd8); send_byte(3); wait(offset,"A:\\>"); CHECK(strstr(serial+offset,"Break"));
        for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
        offset=command("BASIC BASIC\\TESTS\\AUDIOEND.BAS\r","A:\\>"); CHECK(!strstr(serial+offset,"? "));
        for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
        goto finished;
    }
    if(!strcmp(test,"graphics-resources")) {
        unsigned int j; unsigned long attribute; unsigned char slot,hardware;
        offset=command("SCREEN 1:SPRITE 1,1,1,0,3\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("SCREEN 1:SPRITE 1,1,1,0,4\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:SPRLOAD \"BASIC/TESTS/ICON0.SPR\",4\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCREEN 1:CLS 2:PSET 0,8,3:PSET 319,239,4:SCROLL 1\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        CHECK(machine->vera.vram[0x10000]==0x32);
        for(j=0;j<1280;++j) CHECK(machine->vera.vram[0x10000+37120+j]==0x22);
        offset=command("SCREEN 1:CLS 2:SCROLL 30,1\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        for(j=0;j<38400;++j) CHECK(machine->vera.vram[0x10000+j]==0x11);
        command("10 PRINT \"RESOURCE ACTIVE\"\r","Ready");
        command("20 SCREEN 1\r","Ready");
        command("30 SPRLOAD \"BASIC/TESTS/ICON0.SPR\",0\r","Ready");
        command("40 SPRLOAD \"BASIC/TESTS/ICON1.SPR\",1\r","Ready");
        command("50 SPRLOAD \"BASIC/TESTS/ICON2.SPR\",2\r","Ready");
        command("60 SPRLOAD \"BASIC/TESTS/ICON3.SPR\",3\r","Ready");
        command("70 FOR I=0 TO 3:SPRITE 10+I*20,50,1,I,3-I:NEXT I\r","Ready");
        command("80 GOTO 80\r","Ready");
        memset(machine->vera.vram+0x1fc28,0xa5,8);
        offset=command("RUN\r","RESOURCE ACTIVE");
        { uint64_t started=runner.cycles;
          while(machine->vera.vram[0x1fc26]!=12 && runner.cycles-started<UINT64_C(1200000000)) cycles(50000); }
        for(slot=0;slot<4;++slot) {
            unsigned int image=(unsigned int)(0x1D000UL+(3-slot)*128UL);
            hardware=(unsigned char)(slot?slot+1:0); attribute=0x1FC00+hardware*8;
            CHECK(machine->vera.vram[attribute]==(unsigned char)(image>>5));
            CHECK(machine->vera.vram[attribute+1]==0x0E && machine->vera.vram[attribute+6]==12);
            CHECK(machine->vera.vram[attribute+2]==10+slot*20 && machine->vera.vram[attribute+7]==0x50);
        }
        CHECK(machine->vera.vram[0x1fc08]==1 && machine->vera.vram[0x1fc09]==14);
        for(j=0;j<8;++j) CHECK(machine->vera.vram[0x1fc28+j]==0xa5);
        for(slot=0;slot<4;++slot) {
            char path[64]; unsigned char expected[128]; FILE* file;
            snprintf(path,sizeof path,"assets/basic/TESTS/ICON%u.SPR",slot); file=fopen(path,"rb"); CHECK(file);
            CHECK(fread(expected,1,sizeof expected,file)==sizeof expected); CHECK(fclose(file)==0);
            CHECK(!memcmp(machine->vera.vram+0x1d000+slot*128,expected,sizeof expected));
        }
        send_byte(3); wait(offset,"Ready");
        command("80 SPRLOAD \"BASIC/TESTS/ICON2.SPR\",2\r","Ready");
        command("90 PSET 10,10,14\r","Ready"); command("100 GOTO 100\r","Ready");
        offset=command("RUN\r","RESOURCE ACTIVE");
        { uint64_t started=runner.cycles;
          while(machine->vera.vram[0x10645]!=0xe0 && runner.cycles-started<UINT64_C(1200000000)) cycles(50000); }
        CHECK(machine->vera.vram[0x10645]==0xe0);
        for(slot=0;slot<4;++slot) CHECK(!machine->vera.vram[0x1FC06+(slot?slot+1:0)*8]);
        send_byte(3); wait(offset,"Ready");
        offset=command("SCROLL 1\r","Ready"); CHECK(strstr(serial+offset,"Unsupported"));
        offset=command("SCROLL 0\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCROLL 31\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("SCROLL 1,16\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("NEW\r","Ready"); command("10 PRINT \"SCROLL ACTIVE\"\r","Ready");
        command("20 SCREEN 1:CLS 2\r","Ready"); command("30 SCROLL 1:GOTO 30\r","Ready");
        offset=command("RUN\r","SCROLL ACTIVE");
        { uint64_t started=runner.cycles;
          while(machine->vera.regs[13]!=6 && runner.cycles-started<UINT64_C(1200000000)) cycles(50000); }
        cycles(40000000); send_byte(3); wait(offset,"Ready");
        CHECK(strstr(serial+offset,"Break") && machine->vera.regs[13]==0x60);
        offset=command("POLL\r","Ready"); CHECK(!strstr(serial+offset,"Break"));
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\GFXCHK.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"GRAPHICS CHECK COMPLETE") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strcmp(test,"math")) {
        offset=command("PRINT ABS(-32767);\",\";SGN(-20);\",\";SGN(0);\",\";SGN(20)\r","Ready");
        CHECK(strstr(serial+offset," 32767 ,-1 , 0 , 1 \r\n"));
        offset=command("PRINT 7 MOD 3;\",\";-7 MOD 3;\",\";7 MOD -3\r","Ready");
        CHECK(strstr(serial+offset," 1 ,-1 , 1 \r\n"));
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\MATHCHK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: ABS, SGN AND SIGNED MOD"));
        CHECK(strstr(serial+offset,"PASS: RND ADVANCE, REPEAT AND RESEED"));
        CHECK(strstr(serial+offset,"PASS: SEEDED RANDOM AND STRING REPARSE"));
        CHECK(strstr(serial+offset,"MATH CHECK COMPLETE") && !strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
        command("BASIC\r","Ready");
        offset=command("PRINT ABS(-32768)\r","Ready"); CHECK(strstr(serial+offset," 32768 \r\n"));
        offset=command("PRINT 1 MOD 0\r","Ready"); CHECK(strstr(serial+offset,"Division by zero"));
        offset=command("RANDOMIZE 1:PRINT STR$(RND);RND(0);RND(100)\r","Ready");
        CHECK(strstr(serial+offset," .703125 .703125  .3515625 "));
        offset=command("PRINT RND(1\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("RANDOMIZE 1:PRINT RND(RND);RND(0);INT(RND*9)\r","Ready");
        CHECK(strstr(serial+offset," .3515625  .3515625  1 "));
        offset=command("PRINT CHR$(255)>CHR$(0);CHR$(128)<CHR$(255)\r","Ready"); CHECK(strstr(serial+offset,"-1 -1 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"channels-break")) {
        command("10 OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        command("20 PRINT \"CHANNEL ACTIVE\"\r","Ready");
        command("30 GOTO 30\r","Ready");
        command("RUN\r","CHANNEL ACTIVE");
        offset=command("\003","Ready"); CHECK(strstr(serial+offset,"Break"));
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1:CLOSE\r","Ready");
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"gw-output")) {
        offset=command("OPEN \"OS\\BASICNUM.OVL\" FOR OUTPUT AS #2\r","Ready");
        CHECK(strstr(serial+offset,"File error"));
        offset=command("OPEN \"OUTCHK.TXT\" FOR OUTPUT AS #2\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("A$=\"HELLO\":PRINT #2,A$;\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("PRINT #2,\"!\"\r","Ready");
        command("PRINT #2,1.25;-2\r","Ready");
        command("PRINT #2,\"A\",\"B\":PRINT \"CONSOLE\"\r","Ready");
        offset=command("CLOSE #2:PRINT 123\r","Ready"); CHECK(strstr(serial+offset," 123 "));
        command("OPEN \"OUTCHK.TXT\" FOR INPUT AS #2\r","Ready");
        offset=command("LINE INPUT #2,A$:PRINT \"[\";A$;\"]\"\r","Ready");
        CHECK(strstr(serial+offset,"[HELLO!]"));
        offset=command("LINE INPUT #2,A$:PRINT \"[\";A$;\"]\"\r","Ready");
        CHECK(strstr(serial+offset,"[ 1.25 -2 ]"));
        offset=command("LINE INPUT #2,A$:PRINT A$;EOF(2)\r","Ready");
        CHECK(strstr(serial+offset,"A             B-1 "));
        command("CLOSE\r","Ready");
        command("10 A$=\"END-CLOSE\":OPEN \"OUTCHK.TXT\" FOR OUTPUT AS #1\r","Ready");
        command("20 PRINT #1,A$:END\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("OPEN \"OUTCHK.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("LINE INPUT #1,A$:PRINT A$;EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"END-CLOSE-1 "));
        command("CLOSE\r","Ready");
        offset=command("PRINT #1,\"AFTER\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("OPEN \"OS\\BASICNUM.OVL\" FOR APPEND AS #1\r","Ready");
        CHECK(strstr(serial+offset,"File error"));
        offset=command("OPEN \"MAXFILE.DAT\" FOR APPEND AS 2\r","Ready");
        CHECK(strstr(serial+offset,"Program full"));
        offset=command("OPEN \"EXTRA.TXT\" FOR APPEND AS 1\r","Ready");
        CHECK(!strstr(serial+offset,"? "));
        command("PRINT #1,\"FIRST\";:CLOSE 1\r","Ready");
        command("OPEN \"EXTRA.TXT\" FOR APPEND AS #2\r","Ready");
        command("PRINT #2,\"+LAST\":CLOSE\r","Ready");
        command("OPEN \"EXTRA.TXT\" FOR INPUT AS #2\r","Ready");
        offset=command("LINE INPUT #2,A$:PRINT A$;EOF(2)\r","Ready");
        CHECK(strstr(serial+offset,"FIRST+LAST-1 "));
        command("CLOSE\r","Ready");
        command("OPEN \"OUTCHK.TXT\" FOR APPEND AS #1\r","Ready");
        command("PRINT #1,\"ABORT\":A=1/0\r","Ready");
        command("OPEN \"OUTCHK.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("LINE INPUT #1,A$:PRINT A$;EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"END-CLOSE-1 "));
        command("CLOSE\r","Ready");
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"channels")) {
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\READCHK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: TWO CHANNELS, BLANK LINES, ARRAYS AND EOF"));
        CHECK(strstr(serial+offset,"PASS: CLOSE AND REOPEN") && strstr(serial+offset,"FILE READ CHECK COMPLETE"));
        CHECK(!strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
        command("BASIC\r","Ready");
        offset=command("PRINT EOF(1);EOF(2)\r","Ready"); CHECK(strstr(serial+offset,"-1 -1 \r\n"));
        offset=command("PRINT EOF(0)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT EOF(3)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("OPEN \"MIXED.TXT\" FOR INPUT AS #3\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("OPEN \"MIXED.TXT\" FOR INPUT AS #1 X\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("SAVE \"OS\\BASICFIL.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("CLOSE #1:CLOSE #2:CLOSE\r","Ready");
        command("OPEN \"MIXED.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset," 0 \r\n"));
        { uint64_t reads=machine->vera.card.reads;
          offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset," 0 \r\n") && machine->vera.card.reads==reads); }
        offset=command("LINE INPUT #1,A$:PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"one\r\n"));
        offset=command("LINE INPUT #1,A$:PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"two\r\n"));
        offset=command("LINE INPUT #1,A$:PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"three\r\n"));
        offset=command("LINE INPUT #1,A$:PRINT LEN(A$)\r","Ready"); CHECK(strstr(serial+offset," 0 \r\n"));
        offset=command("LINE INPUT #1,A$:PRINT A$;EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"last-1 \r\n"));
        command("CLOSE\r","Ready");
        command("OPEN \"LONGOK.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("LINE INPUT #1,A$:PRINT LEN(A$);EOF(1)\r","Ready"); CHECK(strstr(serial+offset," 255 -1 \r\n"));
        command("CLOSE\r","Ready"); command("A$=\"kept\"\r","Ready");
        command("OPEN \"LONGBAD.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("LINE INPUT #1,A$\r","Ready"); CHECK(strstr(serial+offset,"String too long"));
        offset=command("PRINT A$;EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"kept-1 \r\n"));
        command("OPEN \"EMPTY.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        offset=command("LINE INPUT #1,A$\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("LINE INPUT #1,Z$(0)\r","Ready"); CHECK(strstr(serial+offset,"Array not dimensioned"));
        offset=command("PRINT A$;EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"kept-1 \r\n"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("OPEN \"BASIC/TESTS/READTWO.TXT\" FOR INPUT AS #1\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("A=1/0\r","Ready"); CHECK(strstr(serial+offset,"Division by zero"));
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready"); command("NEW\r","Ready");
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        command("10 PRINT EOF(1):END\r","Ready");
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("LOAD \"MISSING.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        command("OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        command("OPEN \"BASIC/TESTS/READTWO.TXT\" FOR INPUT AS #2\r","Ready"); command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\READCHK.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"FILE READ CHECK COMPLETE") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strcmp(test,"dispatch")) {
        offset=command("pRiNt\t7\r","Ready"); CHECK(strstr(serial+offset," 7 \r\n"));
        offset=command("PRINT1 1\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("REM2\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\CMDCHK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: ASSIGNMENTS, LOOPS AND MIXED READ"));
        CHECK(strstr(serial+offset,"PASS: IF, GOTO, GOSUB/RETURN AND RESTORE"));
        CHECK(strstr(serial+offset,"COMMAND CHECK COMPLETE") && !strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strcmp(test,"files")) {
        offset=command("FILES \"GAMES\"\r","Ready");
        CHECK(strstr(serial+offset,"GAME.COM\r\n") && strstr(serial+offset,"TEXTDEMO.COM\r\n"));
        offset=command("FILES :PRINT \"AFTER DEFAULT\"\r","Ready");
        CHECK(strstr(serial+offset,"OS/\r\n") && strstr(serial+offset,"BASIC/\r\n") && strstr(serial+offset,"AFTER DEFAULT\r\n"));
        offset=command("FILES \"FSDIR\":PRINT \"AFTER PATH\"\r","Ready");
        CHECK(strstr(serial+offset,"ONE.TXT\r\n") && strstr(serial+offset,"EMPTY/\r\n") && strstr(serial+offset,"AFTER PATH\r\n"));
        offset=command("FILES \"FSDIR/EMPTY\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("IF 1 THEN FILES \"GAMES\" ELSE PRINT \"BAD ARM\"\r","Ready");
        CHECK(strstr(serial+offset,"TEXTDEMO.COM\r\n") && !strstr(serial+offset,"\r\nBAD ARM\r\n"));
        offset=command("FILES \"MISSING\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("FILES \"\"\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("FILES \"GAMES\"+\"x\"\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("FILES A$\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("SCREEN 1:FILES \"GAMES\"\r","Ready");
        CHECK(strstr(serial+offset,"Unsupported") && machine->vera.regs[13]==0x60);
        offset=command("FILES \"BASIC\"\r","Ready");
        CHECK(strstr(serial+offset,"LEARN/\r\n") && strstr(serial+offset,"DEMOS/\r\n") &&
              strstr(serial+offset,"TESTS/\r\n"));
        offset=command("FILES \"BASIC/LEARN\"\r","ARRAYS.BAS"); send_byte(3); wait(offset,"Ready");
        CHECK(strstr(serial+offset,"Break"));
        offset=command("FILES \"GAMES\"\r","Ready"); CHECK(strstr(serial+offset,"TEXTDEMO.COM\r\n"));
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\FILECHK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: FILES RETURNED") && strstr(serial+offset,"PASS: GOSUB/RESTORE LINE REFERENCES"));
        CHECK(strstr(serial+offset,"FILE CHECK COMPLETE") && !strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
        goto finished;
    }
    if(!strcmp(test,"data-performance")) {
        uint64_t started,reads;
        command("10 FOR I=1 TO 20:RESTORE 100:READ A,B,C,D:NEXT I\r","Ready");
        command("20 PRINT A+B+C+D:END\r","Ready"); command("100 DATA 1,2,3,4\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 10 \r\n"));
        started=runner.cycles; reads=machine->vera.card.reads;
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 10 \r\n"));
        CHECK(machine->vera.card.reads==reads);
        printf("DATA warm cycles=%llu sd_reads=0\n",(unsigned long long)(runner.cycles-started));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"string-data")) {
        command("BYE\r","A:\\>");
        offset=command("BASIC BASIC\\TESTS\\STRDATA.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: MIXED SCALARS AND ARRAYS"));
        CHECK(strstr(serial+offset,"PASS: RESTORE"));
        CHECK(strstr(serial+offset,"PASS: CAPTURED ARRAY INDEX"));
        CHECK(strstr(serial+offset,"PASS: EXPRESSION INDEX"));
        CHECK(strstr(serial+offset,"STRING DATA CHECK COMPLETE"));
        CHECK(!strstr(serial+offset,"FAIL:") && !strstr(serial+offset,"? "));
        offset=command("BASIC STRBANK.BAS\r","A:\\>");
        CHECK(strstr(serial+offset,"PASS: BANKED STRING DATA") && !strstr(serial+offset,"? "));
        command("BASIC\r","Ready");
        command("10 DATA \"kept\",\"next\",7\r","Ready");
        offset=command("READ A$,B\r","Ready"); CHECK(strstr(serial+offset,"Type mismatch"));
        offset=command("PRINT A$:READ B$:PRINT B$:READ C:PRINT C\r","Ready");
        CHECK(strstr(serial+offset,"kept\r\nnext\r\n 7 \r\n") && !strstr(serial+offset,"? "));
        command("RESTORE\r","Ready");
        offset=command("READ A$,Z$(0)\r","Ready"); CHECK(strstr(serial+offset,"Array not dimensioned"));
        offset=command("READ A$:PRINT A$\r","Ready"); CHECK(strstr(serial+offset,"kept\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"fil-",4)) {
        command("10 OPEN \"BASIC/TESTS/READONE.TXT\" FOR INPUT AS #1\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error in 10"));
        offset=command("PRINT EOF(1)\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        offset=command("A=9:PRINT A\r","Ready"); CHECK(strstr(serial+offset," 9 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"mem-",4)) {
        command("10 DIM A$(0)\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error in 10"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"10 DIM A$(0)"));
        offset=command("A=9:PRINT A\r","Ready"); CHECK(strstr(serial+offset," 9 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"string-depth")) {
        command("DIM A$(0):A$(0)=\"x\"\r","Ready");
        offset=command("PRINT LEN(A$(0))\r","Ready"); CHECK(strstr(serial+offset," 1 \r\n"));
        offset=command("PRINT LEN(A$(LEN(STR$(0))))\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT A$(0)\r","Ready"); CHECK(strstr(serial+offset,"x\r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"extended-strings")) {
        offset=command("DIM A$(100),Q(1):A$=\"scalar\":A$(100)=\"abcdef\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("MID$(A$(100),2,4)=A$(100):PRINT A$;A$(100)\r","Ready"); CHECK(strstr(serial+offset,"scalaraabcdf\r\n"));
        offset=command("N=(A$(100)=\"aabcdf\"):PRINT N;CHR$(255)>CHR$(0)\r","Ready"); CHECK(strstr(serial+offset,"-1 -1 \r\n"));
        command("INPUT \"ARRAY\";A$(100)\r","ARRAY? "); command("kept\r","Ready");
        offset=command("PRINT A$(100);LEN(A$(0));(\"a\")<(\"b\")\r","Ready"); CHECK(strstr(serial+offset,"kept 0 -1 \r\n"));
        offset=command("DIM B$(0)\r","Ready"); CHECK(strstr(serial+offset,"Out of memory"));
        offset=command("A$(101)=\"bad\"\r","Ready"); CHECK(strstr(serial+offset,"Subscript out of range"));
        offset=command("SAVE \"OS\\BASICMEM.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        command("NEW\r","Ready"); command("LOAD \"BASIC\\TESTS\\STREXT.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"STRINGS COMPLETE") && !strstr(serial+offset,"? "));
        offset=command("SAVE \"EXTCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("NEW\r","Ready"); command("LOAD \"EXTCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"STRINGS COMPLETE"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"devices")) {
        offset=command("PRINT DEVICE(0);DEVICE(1);DEVICE(2);DEVICE(3)\r","Ready");
        CHECK(strstr(serial+offset,"-1 -1 -1 -1 \r\n") && !strstr(serial+offset,"? "));
        offset=command("PRINT DEVICE(4);DEVICE(5);DEVICE(6)\r","Ready");
        CHECK(strstr(serial+offset,"-1 -1 -1 \r\n") && !strstr(serial+offset,"? "));
        offset=command("A=3*device(0)+2:PRINT A\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        offset=command("PRINT STR$(DEVICE(0));LEN(STR$(DEVICE(6)))\r","Ready"); CHECK(strstr(serial+offset,"-1 2 \r\n"));
        offset=command("A=DEVICE(-1)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset,"-1 \r\n"));
        offset=command("PRINT DEVICE(7)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("LOAD \"BASIC\\DEMOS\\CAPS.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"VERA -1") && strstr(serial+offset,"FRAME -1") && !strstr(serial+offset,"? "));
        command("SAVE \"CAPSCOPY.BAS\"\r","Ready"); command("NEW\r","Ready");
        command("LOAD \"CAPSCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"VERA -1") && strstr(serial+offset,"FRAME -1"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"conversions")) {
        command("LOAD \"BASIC\\TESTS\\STRALL.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"LEN= 7 ") && strstr(serial+offset,"ASC= 74 ") && strstr(serial+offset,"CHR=A") &&
            strstr(serial+offset,"STR=-32768") && strstr(serial+offset,"VAL=-123 ") && strstr(serial+offset,"ARRAY= 90 ") && strstr(serial+offset,"SUM= 509 ") && strstr(serial+offset,"FUNCTIONS OK"));
        offset=command("A$=\"-32768\":N=VAL(A$):PRINT N;LEN(A$)\r","Ready"); CHECK(strstr(serial+offset,"-32768  6 \r\n"));
        offset=command("N=((LEN(A$)))\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("N=(((LEN(A$))))\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        command("N=VAL(A$)\r","Ready");
        offset=command("N=-VAL(A$)\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT N;-VAL(\"-12\")*2\r","Ready"); CHECK(strstr(serial+offset," 32768  24 \r\n"));
        offset=command("PRINT ASC(CHR$(0));ASC(CHR$(255));LEN(CHR$(0)+\"x\")\r","Ready"); CHECK(strstr(serial+offset," 0  255  2 \r\n"));
        offset=command("PRINT \"X\"+STR$(VAL(A$))+\"Y\"\r","Ready"); CHECK(strstr(serial+offset,"X-32768Y\r\n"));
        offset=command("PRINT VAL(\"1.5\");VAL(\"bad\");VAL(\"\");STR$(32767)\r","Ready"); CHECK(strstr(serial+offset," 1.5  0  0  32767\r\n"));
        offset=command("PRINT ASC(\"\")\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT CHR$(256)\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT VAL(\"32768\")\r","Ready"); CHECK(strstr(serial+offset," 32768 \r\n"));
        command("C$=\" \"\r","Ready");
        command("C$=C$+C$:C$=C$+C$:C$=C$+C$:C$=C$+C$\r","Ready");
        command("C$=C$+C$:C$=C$+C$:C$=C$+C$:C$=C$+LEFT$(C$,127)\r","Ready");
        offset=command("PRINT LEN(C$);VAL(C$)\r","Ready"); CHECK(strstr(serial+offset," 255  0 \r\n"));
        command("C$=LEFT$(C$,249)+\"-32768\"\r","Ready");
        offset=command("N=VAL(C$):PRINT N\r","Ready"); CHECK(strstr(serial+offset,"-32768 \r\n"));
        command("INPUT Q(LEN(\"abc\"))\r","? "); command("9\r","Ready");
        offset=command("PRINT Q(3)\r","Ready"); CHECK(strstr(serial+offset," 9 \r\n"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"ASC(MID$(A$") && !strchr(serial+offset,1));
        offset=command("SAVE \"ALLCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        command("NEW\r","Ready"); command("LOAD \"ALLCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"FUNCTIONS OK"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"ext-",4)) {
        command("10 A=LEN(\"XY\"):PRINT A\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"File error in 10"));
        offset=command("LIST\r","Ready"); CHECK(strstr(serial+offset,"10 A=LEN(\"XY\"):PRINT A"));
        offset=command("PRINT LEN(\"OK\")\r","Ready"); CHECK(strstr(serial+offset,"\r\n 2 \r\nReady"));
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
        command("LOAD \"BASIC\\LEARN\\STRFUNC.BAS\"\r","Ready");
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
        offset=command("one\r\n2\r\nthree\n","Ready"); CHECK(strstr(serial+offset,"one 2 three\r\n"));
        command("BYE\r","A:\\>");
        command("BASIC BASIC\\LEARN\\INPUTSTR.BAS\r","NAME? "); command("Grace\r","CITY? ");
        offset=command("Zurich\r","A:\\>"); CHECK(strstr(serial+offset,"HELLO, Grace") && strstr(serial+offset,"CITY=Zurich"));
        goto finished;
    }
    if(!strcmp(test,"strings")) {
        command("LOAD \"BASIC\\LEARN\\STRINGS.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!") && strstr(serial+offset,"INDEPENDENT= 7 , 8 ,JRE8BOS"));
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
        offset=command("BASIC BASIC\\LEARN\\STRINGS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!"));
        offset=command("BASIC BASIC\\LEARN\\STRINGS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"Hello, JRE8BOS!!!"));
        goto finished;
    }
    if(!strcmp(test,"array-write")) {
        command("DIM A(2):A(0)=0:A(1)=1:A(2)=2\r","Ready");
        offset=command("A(A(A(A(2))))=1234:PRINT A(2)\r","Ready");
        CHECK(strstr(serial+offset," 1234 \r\n") && !strstr(serial+offset,"? "));
        command("A(2)=2\r","Ready");
        offset=command("A(A(A(A(A(2)))))=9\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("PRINT A(2)\r","Ready"); CHECK(strstr(serial+offset," 2 \r\n"));
        command("A(1)=123\r","Ready");
        offset=command("A(1)=1/0\r","Ready"); CHECK(strstr(serial+offset,"Division by zero"));
        offset=command("A(1)=1E39\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error"));
        offset=command("A(1) 5\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("PRINT A(1)\r","Ready"); CHECK(strstr(serial+offset," 123 \r\n"));
        offset=command("A(1)=7 PRINT 987\r","Ready");
        CHECK(strstr(serial+offset,"Syntax error") && !strstr(serial+offset,"\r\n 987 \r\n"));
        offset=command("A(1)=8 Z=99\r","Ready"); CHECK(strstr(serial+offset,"Syntax error"));
        offset=command("PRINT A(1);\",\";Z\r","Ready"); CHECK(strstr(serial+offset," 8 , 0 \r\n"));
        offset=command("IF 1 THEN A(1)=9 ELSE A(1)=1/0\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT A(1)\r","Ready"); CHECK(strstr(serial+offset," 9 \r\n"));
        offset=command("IF 0 THEN A(-1)=9 ELSE A(1)=10\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT A(1)\r","Ready"); CHECK(strstr(serial+offset," 10 \r\n"));
        offset=command("B(0)=1\r","Ready"); CHECK(strstr(serial+offset,"Array not dimensioned"));
        offset=command("A(LEN(\"x\"))=LEN(\"hello\"):PRINT A(1)\r","Ready");
        CHECK(strstr(serial+offset," 5 \r\n") && !strstr(serial+offset,"? "));
        command("NEW\r","Ready");
        command("10 DIM A(0):PRINT \"ARRAY WRITES ACTIVE\"\r","Ready");
        command("20 A(0)=A(0)+1:A(0)=0:GOTO 20\r","Ready");
        offset=command("RUN\r","ARRAY WRITES ACTIVE"); cycles(40000000);
        adapter_timing_begin(); runner.trace=adapter_trace;
        for(unsigned int sample=0;sample<300;++sample) { adapter(0x30,5,1,1); cycles(125000); }
        cycles(2000000); send_byte(3); wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break in 20"));
        CHECK(adapter_phase_min>=1200);
        adapter_observe=0; runner.trace=inspect_trace;
        offset=command("POLL:PRINT MOUSE(0);\",\";MOUSE(1);\",\";MOUSE(4)\r","Ready");
        CHECK(strstr(serial+offset," 300 , 300 , 0 \r\n") && !strstr(serial+offset,"? "));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strcmp(test,"arrays")) {
        command("LOAD \"BASIC\\LEARN\\ARRAYS.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"ARRAY SUM= 21 ") &&
            strstr(serial+offset,"ENDS= 1 , 6 ") && strstr(serial+offset,"SCALAR A= 99 ") &&
            strstr(serial+offset,"CORNERS= 3 , 7 "));
        command("INPUT \"LAST\";A(5)\r","LAST? "); command("9\r","Ready");
        offset=command("SAVE \"ARRCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT A(5)\r","Ready"); CHECK(strstr(serial+offset," 9 \r\n"));
        command("NEW\r","Ready"); offset=command("PRINT A(0)\r","Ready"); CHECK(strstr(serial+offset,"Array not dimensioned"));
        command("DIM B%(15288)\r","Ready");
        offset=command("B%(8190)=-32768:B%(8191)=32767:B%(15288)=-123\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("PRINT B%(0);B%(8190);B%(8191);B%(15288)\r","Ready"); CHECK(strstr(serial+offset," 0 -32768  32767 -123 \r\n"));
        offset=command("B%(-1)=0\r","Ready"); CHECK(strstr(serial+offset,"Subscript out of range"));
        offset=command("B%(15289)=0\r","Ready"); CHECK(strstr(serial+offset,"Subscript out of range"));
        offset=command("DIM B%(0)\r","Ready"); CHECK(strstr(serial+offset,"Array already dimensioned"));
        offset=command("DIM C(0)\r","Ready"); CHECK(strstr(serial+offset,"Out of memory"));
        offset=command("PRINT B%(15288)\r","Ready"); CHECK(strstr(serial+offset,"-123 \r\n"));
        command("BYE\r","A:\\>");
        offset=command("BASIC ARRCOPY.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ARRAY SUM= 21 "));
        offset=command("BASIC BASIC\\LEARN\\ARRAYS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ARRAY SUM= 21 "));
        offset=command("BASIC BASIC\\LEARN\\ARRAYS.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"ARRAY SUM= 21 "));
        goto finished;
    }
    if(!strncmp(test,"flow",4)) {
        offset=command("LOAD \"BASIC\\LEARN\\FLOW.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
        offset=command("RUN\r","Ready");
        CHECK(strstr(serial+offset,"TOTAL= 36 ") && strstr(serial+offset,"SUBROUTINE RETURNED") &&
            strstr(serial+offset,"FLOW COMPLETE") && !strstr(serial+offset,"SKIP FAILED"));
        command("SAVE \"FLOWCOPY.BAS\"\r","Ready"); command("NEW\r","Ready");
        command("LOAD \"FLOWCOPY.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"TOTAL= 36 ") && strstr(serial+offset,"FLOW COMPLETE"));
        command("NEW\r","Ready"); command("10 GOSUB 10\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Control stack full in 10"));
        command("NEW\r","Ready"); command("10 RETURN\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"RETURN without GOSUB in 10"));
        command("NEW\r","Ready"); command("10 FOR I%=32767 TO 32767:NEXT I%\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"Range/depth error in 10"));
        command("NEW\r","Ready"); command("10 FOR I=2 TO 1:PRINT 9\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"FOR/NEXT error in 10"));
        command("LOAD \"FLOWBANK.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 6 \r\n"));
        command("LOAD \"FLOWZERO.BAS\"\r","Ready");
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 88 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    if(!strncmp(test,"writer-",7)) {
        command("10 PRINT 42\r","Ready"); command("A=17\r","Ready");
        offset=command("SAVE \"FAIL.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
        offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset," 17 \r\n"));
        offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 42 \r\n"));
        command("BYE\r","A:\\>"); goto finished;
    }
    command("30 PRINT A\r","Ready"); command("10 A=2\r","Ready"); command("20 A=A*7\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 14 \r\n"));
    command("LOAD \"BASIC/LEARN/COUNT.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 1 ") && strstr(serial+offset,"COUNT 5 "));
    command("LOAD \"BAD.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 5 "));
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    offset=command("PRINT A\r","Ready"); CHECK(strstr(serial+offset," 6 \r\n"));
    command("NEW\r","Ready"); command("LOAD \"COUNT2.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"COUNT 5 "));
    command("NEW\r","Ready"); command("10 PRINT 21\r","Ready"); command("20 END\r","Ready");
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("NEW\r","Ready"); command("LOAD \"COUNT2.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 21 \r\n") && !strstr(serial+offset,"COUNT 5 "));
    offset=command("SAVE \"MISSING\\FAIL.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 21 \r\n"));
    offset=command("SAVE \"\\os\\bAsIc.oVl\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    offset=command("SAVE \"\\OS\\FWRITE.OVL\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    offset=command("SAVE \"\\OS\\BASIC.COM\"\r","Ready"); CHECK(strstr(serial+offset,"File error"));
    command("NEW\r","Ready"); offset=command("SAVE \"EMPTY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("LOAD \"COUNT2.BAS\"\r","Ready"); command("LOAD \"EMPTY.BAS\"\r","Ready");
    offset=command("LIST\r","Ready"); CHECK(!strstr(serial+offset,"10 PRINT"));
    offset=command("SAVE \"COUNT2.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("LOAD \"BASIC/LEARN/COUNT.BAS\"\r","Ready"); command("LOAD \"COUNT2.BAS\"\r","Ready");
    offset=command("LIST\r","Ready"); CHECK(!strstr(serial+offset,"COUNT"));
    command("LED 1,1\r","Ready"); CHECK(machine->uart.mcr&4);
    command("LED 1,0\r","Ready"); CHECK(!(machine->uart.mcr&4));
    offset=command("PRINT (((1+2)*3))\r","Ready"); CHECK(strstr(serial+offset," 9 \r\n"));
    offset=command("PRINT -32768/-1\r","Ready"); CHECK(strstr(serial+offset," 32768 \r\n"));
    command("NEW\r","Ready"); command("10 GOTO 10\r","Ready");
    offset=used;
    { const uint8_t run[]={'R','U','N','\r'},stop=3; unsigned int i;
      for(i=0;i<sizeof run;++i) {
          CHECK(emu_uart_queue_input(&machine->uart,run+i,1,machine->now)==EMU_OK); cycles(200000);
      }
      /* Allow the source service to finish binding the one numbered line.
       * A break during source translation has no running line number. */
      cycles(30000000);
      CHECK(emu_uart_queue_input(&machine->uart,&stop,1,machine->now)==EMU_OK); }
    wait(offset,"Ready"); CHECK(strstr(serial+offset,"Break in 10"));
    command("LOAD \"LARGE.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset,"BANKED PROGRAM OK"));
    command("5 PRINT 123\r","Ready"); command("10000 PRINT 456\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 123 \r\n") && strstr(serial+offset," 456 \r\n"));
    offset=command("SAVE \"BIGCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("NEW\r","Ready"); command("LOAD \"BIGCOPY.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 456 \r\n"));
    command("LOAD \"LATEBAD.BAS\"\r","Ready"); command("LOAD \"TOOBIG.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 456 \r\n"));
    command("5\r","Ready"); command("10000\r","Ready"); command("10010\r","Ready");
    command("20000 PRINT 789\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 789 \r\n"));
    offset=command("LOAD \"MAX.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 321 \r\n"));
    offset=command("SAVE \"MAXCOPY.BAS\"\r","Ready"); CHECK(!strstr(serial+offset,"? "));
    command("NEW\r","Ready"); command("LOAD \"MAXCOPY.BAS\"\r","Ready");
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 321 \r\n"));
    offset=command("LOAD \"OVERMAX.BAS\"\r","Ready"); CHECK(strstr(serial+offset,"? "));
    offset=command("RUN\r","Ready"); CHECK(strstr(serial+offset," 321 \r\n"));
    command("BYE\r","A:\\>");
    command("ECHO HELLO >ECHO.TXT\r","A:\\>"); command("ECHO WORLD >>ECHO.TXT\r","A:\\>");
    offset=command("TYPE ECHO.TXT\r","A:\\>"); CHECK(strstr(serial+offset,"HELLO\r\nWORLD\r\n"));
    offset=command("BASIC BASIC/LEARN/COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5 "));
    offset=command("BASIC BASIC/LEARN/COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5 "));
    offset=command("BASIC BASIC/LEARN/COUNT.BAS\r","A:\\>"); CHECK(strstr(serial+offset,"COUNT 5 "));
    CHECK(!strstr(serial,"? Syntax error in"));
finished:
    if(!strcmp(test,"gw-baseline")) printf("PASS: %s seven GW-BASIC source comparisons\n",argv[1]);
    else if(!strcmp(test,"bench-wide")) printf("PASS: %s BENCH totals beyond 64K and block bounds\n",argv[1]);
    else if(!strcmp(test,"cache-check")) printf("PASS: %s combined BASIC cache check and cached relaunch\n",argv[1]);
    else if(!strcmp(test,"atom-check")) printf("PASS: %s engine atom check file\n",argv[1]);
    else if(!strcmp(test,"brickrun-cache")) printf("PASS: %s cached BRICKRUN pointer and collection reset\n",argv[1]);
    else if(!strcmp(test,"rom-monitor")) printf("PASS: %s ROM recovery monitor commands\n",argv[1]);
    else if(!strcmp(test,"audit-palette")) printf("PASS: %s ROM uploaded all 512 palette bytes\n",argv[1]);
    else if(!strcmp(test,"audit-utilities")) printf("PASS: %s utility file round trip and decimal output\n",argv[1]);
    else if(!strcmp(test,"audit-bank-raw")) printf("PASS: %s raw BANK diagnostics preserve all bank bytes\n",argv[1]);
    else if(!strcmp(test,"audit-bank-api")) printf("PASS: %s bank catalog capacity and ownership checks\n",argv[1]);
    else if(!strcmp(test,"audit-console")) printf("PASS: %s VERA console cursor beyond column 31\n",argv[1]);
    else if(!strcmp(test,"audit-frontends")) printf("PASS: %s file frontends, root paths, append and parser failures\n",argv[1]);
    else if(!strcmp(test,"audit-bank-load")) printf("PASS: %s exact-fit BANK load with only one free bank\n",argv[1]);
    else if(!strcmp(test,"fat-mutation")) printf("PASS: %s FAT mutation utility round trip\n",argv[1]);
    else if(!strcmp(test,"sieve")) printf("PASS: %s SIEVE at %s Hz\n",argv[1],getenv("JRE8BOS_SIEVE_HZ")?getenv("JRE8BOS_SIEVE_HZ"):"10000000");
    else if(!strncmp(test,"gw-",3) || !strcmp(test,"rtc") || !strcmp(test,"lcd"))
        printf("PASS: %s BASIC %s\n",argv[1],test);
    else printf("PASS: %s BASIC %s: SAVE/LOAD or overlay recovery at 10 MHz\n",argv[1],test);
    emu_runner_destroy(&runner); emu_machine_destroy(machine); free(machine); return 0;
}
