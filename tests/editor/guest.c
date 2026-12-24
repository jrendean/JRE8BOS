#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include "../../src/include/driver_input_adapter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static emu_machine* machine;
static emu_runner runner;
static char serial[262144];
static unsigned int used;
static unsigned char edit_case;
static const char* screenshot_case;
static unsigned int held_cell;
static unsigned char held_char,hold_screen;
static unsigned int audible;
static uint64_t deadline=UINT64_C(1200000000);
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"FAIL %u: %s\n%s\n",__LINE__,#c,serial); exit(1); } } while(0)
#include "../common/guest_video.h"
static void cycles(uint64_t);
static void screenshot(const char* board,const char* view) {
    char path[160];cycles(5000000);snprintf(path,sizeof path,"output/tests/edit/%s-%s-%s.bmp",board,screenshot_case,view);guest_frame(&machine->vera,path);
}
static void output(void* context,emu_tick tick,uint8_t data) {
    (void)context; (void)tick; CHECK(used+1<sizeof serial); serial[used++]=(char)data;
}
static void cycles(uint64_t n) {
    CHECK(emu_runner_cycles(&runner,n)==EMU_OK);
    if(hold_screen) CHECK(machine->vera.vram[held_cell]==held_char);
}
static void wait(unsigned int offset,const char* text) {
    uint64_t start=runner.cycles;
    while(!strstr(serial+offset,text) && runner.cycles-start<deadline) cycles(50000);
    if(!strstr(serial+offset,text)) fprintf(stderr,"Waiting for: %s\n",text);
    CHECK(strstr(serial+offset,text));
    while(machine->uart.tx_busy || machine->uart.tx_count) cycles(1000);
}
static void send(const char* text) {
    /* A terminal sends a complete CSI frame on the wire without waiting for
     * the guest to consume each byte. Keep deliberately split ESC tests below
     * separate; the producer must not add dispatch-dependent inter-byte gaps. */
    if(text[0]==27 && text[1]=='[' && text[2] && !text[3]) {
        uint64_t start=runner.cycles;
        CHECK(emu_uart_queue_input(&machine->uart,(const uint8_t*)text,3,machine->now)==EMU_OK);
        while(machine->uart.input_count || machine->uart.rx_busy || machine->uart.rx_count) {
            CHECK(runner.cycles-start<UINT64_C(100000000));cycles(1000);
        }
        return;
    }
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
static void dialog_metric(const char* board,const char* phase,uint64_t started,unsigned int bytes) {
    printf("DIALOG %s %s: %llu cycles, %u serial bytes\n",board,phase,
           (unsigned long long)(runner.cycles-started),used-bytes);fflush(stdout);
}
static void dialog_nav(unsigned char direction) {
    unsigned int offset=used;
    CHECK(emu_gpio_queue_input(&machine->gpio,INPUT_ADAPTER_MSG_KEY_NAV|
        ((uint32_t)INPUT_ADAPTER_DEV_KEYBOARD<<8)|((uint32_t)direction<<16))==EMU_OK);
    wait(offset,"\033[?25h");
}
static void dialog_writes(unsigned int offset,unsigned int top,unsigned int bottom,unsigned int left,unsigned int right) {
    unsigned int i=offset,x=65535,y=65535,a,b;unsigned char second,c;
    /* Independent ANSI observer: unchanged dialog chrome must receive no text
     * writes during list navigation. Cursor/style sequences are permitted. */
    while(i<used) {
        c=(unsigned char)serial[i++];
        if(c==27 && i<used && serial[i]=='[') {
            ++i;a=b=0;second=0;
            while(i<used) {
                c=(unsigned char)serial[i++];
                if(c>='@' && c<='~') break;
                if(c==';') second=1;
                else if(c>='0' && c<='9') {if(second) b=b*10+c-'0';else a=a*10+c-'0';}
            }
            CHECK(c!='J' && c!='K');
            if(c=='H') {y=a-1;x=b-1;}
        } else if(c>=32) {CHECK(y>=top && y<=bottom && x>=left && x<=right);++x;}
    }
}
static void preserved(unsigned int offset) {
    CHECK(!strstr(serial+offset,"\033[?1049l"));
    CHECK(!strstr(serial+offset,"\033[?1049h"));
    CHECK(!strstr(serial+offset,"\033[2J"));
}
static void footer(const char* text) {
    uint64_t start=runner.cycles; unsigned int i,base=(edit_case?24:23)*256;
    if(edit_case) {
        if(!strncmp(text,"Save as:",8)) {base=2*256+36*2;text="Save as";}
        else if(!strncmp(text,"Open:",5)) {base=2*256+36*2;text="Open";}
        else if(!strncmp(text,"Find:",5) || !strncmp(text,"Discard",7)) base=7*256+16*2;
    }
    for(;;) {
        for(i=0;text[i] && machine->vera.vram[base+i*2]==(uint8_t)text[i];++i) {}
        if(!text[i]) return;
        if(runner.cycles-start>=deadline) fprintf(stderr,"Expected footer: %s\n",text);
        CHECK(runner.cycles-start<deadline); cycles(1000);
    }
}
static void cell(unsigned int at,unsigned char expected) {
    uint64_t start=runner.cycles;
    while(machine->vera.vram[at]!=expected) {
        if(runner.cycles-start>=deadline) fprintf(stderr,"Cell %u: expected %02X, got %02X; PC=%04X\n",at,expected,machine->vera.vram[at],emu_cpu_inspect(runner.cpu).pc);
        CHECK(runner.cycles-start<deadline);cycles(50000);
    }
}
static void unused_rows(unsigned int first,unsigned int last,unsigned char leading) {
    unsigned int y,x;
    /* An independent screen oracle: a loaded one-line document must erase
     * the entire former picker rectangle, not merely replace its first text. */
    for(y=first;y<=last;++y) for(x=0;x<78;++x) {
        unsigned int at=y*256+(x+(edit_case?1:0))*2;
        if(machine->vera.vram[at]!=(x? ' ':leading) ||
           machine->vera.vram[at+1]!=(edit_case?0x61:0x0F)) {
            fprintf(stderr,"Stale cell at %u,%u: %02X attribute %02X\n",x,y,machine->vera.vram[at],machine->vera.vram[at+1]);
            CHECK(0);
        }
    }
}
#define blank_rows(first,last) unused_rows(first,last,' ')
static void savekeys(const char* text,unsigned int at) {
    unsigned int offset=used;
    held_cell=at;held_char=machine->vera.vram[at];hold_screen=1;
    editkeys(text);footer("Written");hold_screen=0;preserved(offset);
}
static void mouse_event(unsigned char type,int x,int y) {
    uint32_t packet=type|((uint32_t)INPUT_ADAPTER_DEV_MOUSE<<8)|((uint32_t)(uint8_t)x<<16)|((uint32_t)(uint8_t)y<<24);
    CHECK(emu_gpio_queue_input(&machine->gpio,packet)==EMU_OK);cycles(5000000);
}
static void click(void) {mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,1,0);mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,0,0);}
static void mouse_at(unsigned int x,unsigned int y) {
    unsigned int i,dx=x*8,dy=y*16;
    for(i=0;i<6;++i) mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,-127,127);
    while(dx || dy) {
        unsigned int step_x=dx>127?127:dx,step_y=dy>127?127:dy;
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,(int)step_x,-(int)step_y);
        dx-=step_x;dy-=step_y;
    }
}
static void dialog_os(void) {
    unsigned int row;
    for(row=8;row<20;++row) {
        unsigned int at=row*256+48*2;
        if(machine->vera.vram[at]=='O' && machine->vera.vram[at+2]=='S' && machine->vera.vram[at+4]==' ') break;
    }
    CHECK(row<20);mouse_at(50,row);click();cell(6*256+14*2,'O');cell(6*256+15*2,'S');
}
static void audio(void* context,int16_t left,int16_t right) {
    (void)context;if(left || right) ++audible;
}
static void picker_open(const char* keys) {
    unsigned int offset=used;send(keys);wait(offset,"Open file");
    wait(offset,"\033[22;13H+"); /* Last row: every entry is now painted. */
}
static void picker_choose(const char* name) {
    unsigned int page,row,i,current=0,found,offset,is_directory;
    for(page=0;page<20;++page) {
        found=12;
        for(row=0;row<12;++row) {
            unsigned int at=(6+row)*256+12*2;
            if(machine->vera.vram[at]=='>') current=row;
            for(i=0;name[i] && machine->vera.vram[at+4+i*2]==(unsigned char)name[i];++i) {}
            if(!name[i] && (machine->vera.vram[at+4+i*2]==' ' || machine->vera.vram[at+4+i*2]=='/')) found=row;
        }
        if(found<12) {
            while(current<found) {send("j");++current;cell((6+current)*256+24,'>');}
            while(current>found) {send("k");--current;cell((6+current)*256+24,'>');}
            is_directory=machine->vera.vram[(6+found)*256+28+strlen(name)*2]=='/';
            offset=used;send("\r");
            if(is_directory) wait(offset,"\033[22;13H+");
            return;
        }
        CHECK(machine->vera.vram[18*256+26]=='M'); /* More, not a wrapped search. */
        offset=used;send("n");wait(offset,"\033[22;13H+");
    }
    fprintf(stderr,"Picker cannot find %s\n",name);CHECK(0);
}
int main(int argc,char** argv) {
    unsigned int offset,cancel_offset;
    unsigned int clock_hz;
    CHECK(argc==5 || argc==6);clock_hz=argc==6?(unsigned int)strtoul(argv[5],0,10):10000000;
    screenshot_case=argv[4];
    edit_case=(unsigned char)!strncmp(argv[4],"edit-",5); machine=malloc(sizeof *machine); CHECK(machine);
    CHECK(emu_board_find(argv[1])); emu_machine_init(machine,emu_board_find(argv[1]));
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK); CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,clock_hz)==EMU_OK); machine->uart.output=output;
    if(!strncmp(argv[4],"picker",6)) deadline=UINT64_C(200000000);
    wait(0,"A:\\>");
    if(!strcmp(argv[4],"picker")) {
        edit_case=1;command("EDIT EDIT.TXT\r","\033[?25h");editkeys("X");offset=used;
        picker_open("\014");picker_choose("PICKTEST");picker_choose("F16.TXT");
        wait(offset,"\033[?25h");cell(514,'P');blank_rows(3,22);
        editkeys("\002");cell(514,'X');cell(516,'O');
        offset=used;picker_open("\014");picker_choose("PICKTEST");picker_choose("F16.TXT");
        wait(offset,"\033[?25h");blank_rows(3,22);editkeys("\002");cell(514,'X');
        picker_open("\014");cancel_offset=used;send("\033");wait(cancel_offset,"\033[?25h");
        cell(514,'X');preserved(offset);
        blank_rows(4,22);
        savekeys("\023",514);command("\021","A:\\>");
        offset=command("TYPE EDIT.TXT\r","A:\\>");CHECK(strstr(serial+offset,"XONE\r\nTWO\r\n"));
        edit_case=0;command("VI EDIT.TXT\r","\033[?25h");offset=used;
        editkeys(":e PICKTEST/A.TXT\r");cell(0,'C');unused_rows(2,21,'~');
        editkeys(":bd\r");cell(0,'X');preserved(offset);command(":q!\r","A:\\>");
    } else if(!strcmp(argv[4],"picker-mod")) {
        machine->vera.audio.output=audio;
        picker_open("MODPLAY\r");send("\033");wait(used,"A:\\>");CHECK(!machine->vera.audio.rate);
        picker_open("MODPLAY\r");picker_choose("PICKTEST");picker_choose("B.MOD");
        offset=used;wait(offset,"MODPLAY stopped");wait(offset,"A:\\>");CHECK(audible && !machine->vera.audio.rate);
        CHECK(!strstr(serial,"underrun") && !strstr(serial,"MODPLAY failed"));
        offset=command("MODPLAY MODS/PROBE.MOD\r","MODPLAY stopped");wait(offset,"A:\\>");
        CHECK(!strstr(serial+offset,"MODPLAY failed"));
    } else if(!strcmp(argv[4],"picker-missing")) {
        edit_case=1;command("EDIT EDIT.TXT\r","\033[?25h");editkeys("X\014");
        footer("Cannot load OS/FPICK.OVL");cell(514,'X');editkeys("\021");footer("Discard all? Y/N: ");command("y","A:\\>");
        offset=command("MODPLAY\r","A:\\>");CHECK(strstr(serial+offset,"cannot load OS/FPICK.OVL"));
        offset=command("MODPLAY MODS/PROBE.MOD\r","A:\\>");CHECK(strstr(serial+offset,"cannot load OS/PCMGAIN.OVL"));
        CHECK(!machine->vera.audio.rate);
    } else if(!strcmp(argv[4],"escape")) {
        uint64_t started,elapsed;
        unsigned char ien,line,ctrl;
        command("VI EDIT.TXT\r","\033[?25h");editkeys("iX");
        ien=machine->vera.regs[6];line=machine->vera.regs[8];ctrl=machine->vera.ctrl;
        machine->vera.regs[7]|=1; /* Pending VSYNC belongs to the client. */
        offset=used;started=runner.cycles;send("\033");
        while(used==offset && runner.cycles-started<clock_hz/20) cycles(1000);
        elapsed=(runner.cycles-started)*UINT64_C(1000000)/clock_hz;
        /* Includes editor dispatch/render preparation, especially at 5 MHz;
         * this is a user-visible response bound, not a decoder-only profile. */
        CHECK(used>offset && elapsed>=7000 && elapsed<30000);
        CHECK(machine->vera.regs[6]==ien && machine->vera.regs[8]==line &&
              machine->vera.ctrl==ctrl && (machine->vera.regs[7]&1));
        wait(offset,"\033[?25h");cell(22*256,'N');
        /* A real delayed serial arrow must move rather than leave insert mode. */
        editkeys("i");offset=used;send("\033");cycles(clock_hz/1000);
        send("[");cycles(clock_hz/1000);send("D");wait(offset,"\033[?25h");
        editkeys("Y");cell(0,'Y');cell(2,'X');
        command("\033","\033[?25h");cell(22*256,'N');command(":q!\r","A:\\>");
        edit_case=1;
        command("EDIT EDIT.TXT\r","\033[?25h");editkeys("\017");footer("Open: ");
        command("\033","\033[?25h");editkeys("Z");cell(514,'Z');cell(516,'O');
        editkeys("\021");footer("Discard all? Y/N: ");command("y","A:\\>");
        printf("ESCAPE %s %u Hz: first response %llu us; arrows, VI mode and EDIT dialog OK\n",
               argv[1],clock_hz,(unsigned long long)elapsed);
    } else if(!strcmp(argv[4],"edit-dialog-perf") || !strcmp(argv[4],"edit-dialog-baseline")) {
        uint64_t started;unsigned int bytes,i;unsigned char budget=(unsigned char)!strcmp(argv[4],"edit-dialog-perf");
        deadline=UINT64_C(200000000);
        command("CD DGPERF\r","DGPERF>");command("EDIT\r","\033[?25h");
        started=runner.cycles;bytes=used;editkeys("\017");
        dialog_metric(argv[1],"open",started,bytes);footer("Open: ");
        if(budget) CHECK(runner.cycles-started<UINT64_C(20000000) && used-bytes<3000);
        editkeys("\t");cell(8*256+13*2,'>');
        started=runner.cycles;bytes=used;dialog_nav(INPUT_ADAPTER_KEY_DOWN);
        dialog_metric(argv[1],"selection",started,bytes);cell(9*256+13*2,'>');cell(8*256+13*2,' ');
        if(budget) {CHECK(runner.cycles-started<UINT64_C(800000) && used-bytes<160);dialog_writes(bytes,8,9,12,42);}
        started=runner.cycles;bytes=used;offset=used;
        CHECK(emu_gpio_queue_input(&machine->gpio,INPUT_ADAPTER_MSG_MOUSE_WHEEL|((uint32_t)INPUT_ADAPTER_DEV_MOUSE<<8)|((uint32_t)255<<16))==EMU_OK);
        wait(offset,"\033[?25h");dialog_metric(argv[1],"wheel",started,bytes);cell(10*256+13*2,'>');
        if(budget) {CHECK(runner.cycles-started<UINT64_C(800000) && used-bytes<160);dialog_writes(bytes,9,10,12,42);}
        started=runner.cycles;bytes=used;dialog_nav(INPUT_ADAPTER_KEY_RIGHT);
        dialog_metric(argv[1],"page",started,bytes);cell(8*256+15*2,'1');cell(8*256+16*2,'1');cell(8*256+48*2,' ');
        if(budget) {CHECK(runner.cycles-started<UINT64_C(8000000) && used-bytes<600);dialog_writes(bytes,8,19,9,70);}
        started=runner.cycles;bytes=used;dialog_nav(INPUT_ADAPTER_KEY_RIGHT);
        dialog_metric(argv[1],"last-page",started,bytes);cell(8*256+15*2,'2');cell(8*256+16*2,'3');
        if(budget) {CHECK(runner.cycles-started<UINT64_C(8000000) && used-bytes<600);dialog_writes(bytes,8,19,9,70);}
        for(i=9;i<20;++i) cell(i*256+14*2,' ');
        cell(2*256+9*2,218);cell(22*256+9*2,192);
        editkeys("A");started=runner.cycles;bytes=used;editkeys("A");
        dialog_metric(argv[1],"filename",started,bytes);
        if(budget) {CHECK(runner.cycles-started<UINT64_C(600000) && used-bytes<96);dialog_writes(bytes,4,4,24,65);}
        editkeys("\033");command("\021","DGPERF>");command("CD \\\r","A:\\>");
    } else if(!strcmp(argv[4],"edit-cwd-paths")) {
        deadline=UINT64_C(100000000);
        printf("PATH %s: absolute EDIT load/save and decoy protection\n",argv[1]);fflush(stdout);
        command("CD OS\r","OS>");command("EDIT /EDIT.TXT\r","\033[?25h");
        cell(514,'O');cell(3*256+2,'T');
        editkeys("X\023");footer("Written");command("\021","OS>");
        offset=command("TYPE /EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"XONE\r\nTWO\r\n"));
        offset=command("TYPE EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"DECOY\r\n"));
        printf("PATH %s: absolute VI load/save\n",argv[1]);fflush(stdout);
        edit_case=0;command("VI /EDIT.TXT\r","\033[?25h");cell(0,'X');
        editkeys("iY\003");command(":wq\r","OS>");
        offset=command("TYPE /EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"YXONE\r\nTWO\r\n"));
        offset=command("TYPE EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"DECOY\r\n"));
        printf("PATH %s: parent-relative path and two-buffer return\n",argv[1]);fflush(stdout);
        edit_case=1;command("EDIT ../EDIT.TXT\r","\033[?25h");cell(514,'Y');
        editkeys("Z\017/LONG.TXT\r");cell(514,'L');editkeys("\002");cell(514,'Z');
        editkeys("\023");footer("Written");command("\021","OS>");
        offset=command("TYPE /EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"ZYXONE\r\nTWO\r\n"));
        printf("PATH %s: full 31-byte canonical path\n",argv[1]);fflush(stdout);
        command("EDIT /A/BCDEFGH/IJKLMNOP/QRSTUVWX.TXT\r","\033[?25h");cell(514,'B');
        editkeys("Q\023");footer("Written");command("\021","OS>");
        offset=command("TYPE /A/BCDEFGH/IJKLMNOP/QRSTUVWX.TXT\r","OS>");CHECK(strstr(serial+offset,"QBOUNDARY\r\n"));
        printf("PATH %s: relative VI open, Save as and subsequent save\n",argv[1]);fflush(stdout);
        edit_case=0;command("VI EDIT.TXT\r","\033[?25h");cell(0,'D');
        editkeys("iR\003:saveas COPY.TXT\r");footer("Written");
        editkeys("0iS\003");command(":wq\r","OS>");
        offset=command("TYPE COPY.TXT\r","OS>");CHECK(strstr(serial+offset,"SRDECOY\r\n"));
        offset=command("TYPE EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"DECOY\r\n"));
        offset=command("TYPE /EDIT.TXT\r","OS>");CHECK(strstr(serial+offset,"ZYXONE\r\nTWO\r\n"));
        command("CD \\\r","A:\\>");
    } else if(!strcmp(argv[4],"edit-system-wheel")) {
        unsigned int mode;
        /* First launch reads a persisted INVERT file at boot; later launches
         * exercise real writer invalidation and resident reload, not mocks. */
        for(mode=0;mode<4;++mode) {
            printf("WHEEL %s: document mode %u\n",argv[1],mode);fflush(stdout);
            if(mode==1) command("ECHO NORMAL > A:/OS/WHEEL.CFG\r","A:\\>");
            if(mode==2) command("ECHO INVERT > A:/OS/WHEEL.CFG\r","A:\\>");
            if(mode==2) command("MEDIA REFRESH\r","A:\\>");
            if(mode==3) command("ECHO INVERTXX > A:/OS/WHEEL.CFG\r","A:\\>");
            command("EDIT LONG.TXT\r","\033[?25h");
            mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,(mode&1)?-1:1,0);cell(524,'1');
            mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,(mode&1)?1:-1,0);cell(524,'0');
            command("\021","A:\\>");
        }
        command("CD DGPERF\r","DGPERF>");
        printf("WHEEL %s: dialogs from subdirectory\n",argv[1]);fflush(stdout);
        command("ECHO INVERT > A:/OS/WHEEL.CFG\r","DGPERF>");
        command("EDIT\r","\033[?25h");editkeys("\017\t");cell(8*256+26,'>');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,1,0);cell(9*256+26,'>');cell(8*256+26,' ');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,-1,0);cell(8*256+26,'>');
        editkeys("\033");picker_open("\014");cell(6*256+24,'>');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,1,0);cell(7*256+24,'>');cell(6*256+24,' ');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,-1,0);cell(6*256+24,'>');
        editkeys("\033");command("\021","DGPERF>");
        command("DEL A:/OS/WHEEL.CFG\r","DGPERF>");command("CD \\\r","A:\\>");
        printf("WHEEL %s: deleted preference fallback\n",argv[1]);fflush(stdout);
        command("EDIT LONG.TXT\r","\033[?25h");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,-1,0);cell(524,'1');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,1,0);cell(524,'0');command("\021","A:\\>");
    } else if(!strcmp(argv[4],"edit-dialog-navigation")) {
        command("EDIT\r","\033[?25h");editkeys("Z\023");footer("Save as: ");
        dialog_os();editkeys("SCOPE.TXT");mouse_at(20,21);click();footer("Written");
        command("\021","A:\\>");offset=command("TYPE OS/SCOPE.TXT\r","A:\\>");CHECK(strstr(serial+offset,"Z"));
        command("EDIT\r","\033[?25h");editkeys("\017");footer("Open: ");dialog_os();
        editkeys("*.TXT\r");cell(8*256+14*2,'S');mouse_at(16,8);click();
        editkeys("\r");cell(2*256+2,'Z');command("\021","A:\\>");
    } else if(!strcmp(argv[4],"edit-dialog-missing") || !strcmp(argv[4],"edit-dialog-corrupt")) {
        command("EDIT\r","\033[?25h");editkeys("X\023");cell(24*256,'S');
        editkeys("FALLBACK.TXT\r");cell(2*256+2,'X');command("\021","A:\\>");
        offset=command("TYPE FALLBACK.TXT\r","A:\\>");CHECK(strstr(serial+offset,"X"));
    } else if(!strcmp(argv[4],"edit-visual")) {
        uint64_t started;unsigned int bytes,i;
        command("EDIT\r","\033[?25h");started=runner.cycles;bytes=used;
        editkeys("abcdefghijklmnop");
        printf("VISUAL %s: typing %llu cycles, %u bytes\n",argv[1],
               (unsigned long long)(runner.cycles-started),used-bytes);fflush(stdout);
        CHECK(runner.cycles-started<UINT64_C(8000000) && used-bytes<4096);
        for(i=0;i<16;++i) cell(2*256+2+i*2,(unsigned char)('a'+i));
        cell(256,218);cell(23*256,192);cell(24*256+1,0x30);
        screenshot(argv[1],"dos-document");
        editkeys("\023");cell(2*256+9*2,218);cell(4*256+11*2,'F');
        screenshot(argv[1],"dos-save");editkeys("VISUAL.TXT\r");
        cell(2*256+2,'a');command("\021","A:\\>");
        offset=command("TYPE VISUAL.TXT\r","A:\\>");CHECK(strstr(serial+offset,"abcdefghijklmnop"));
        command("EDIT\r","\033[?25h");editkeys("\017");
        cell(2*256+9*2,218);screenshot(argv[1],"dos-open");
        editkeys("VISUAL.TXT\r");cell(2*256+2,'a');
        editkeys("X\021");cell(7*256+14*2,218);screenshot(argv[1],"dos-discard");
        command("y","A:\\>");
    } else if(!strcmp(argv[4],"vi-keyboard")) {
        command("VI LONG.TXT\r","\033[?25h");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,-1,0);cell(10,'0');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,1,0);cell(10,'0');
        command("2","\033[?25h");mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,-1,0);
        command("jiX\003:wq\r","A:\\>");
        offset=command("TYPE LONG.TXT\r","A:\\>");CHECK(strstr(serial+offset,"XLINE02"));
    } else if(!strcmp(argv[4],"edit-controls")) {
        command("EDIT EDIT.TXT\r","\033[?25h");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,8,-32);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,1,0);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,16,0);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,0,0);
        cell(515,0xC0);cell(517,0xC0); /* Half-open selection: ON. */
        editkeys("\003");footer("Copied");editkeys("\005\026");cell(514+8,'N');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,8,0);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,1,0);mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,16,0);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,0,0);editkeys("\030");cell(514+6,' ');
        editkeys("\032");cell(514+8,'N'); /* Character cut and undo. */
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,-16,0);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,1,0);mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,16,0);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,0,0);editkeys("\026");cell(514+8,'N');
        savekeys("\023",514);command("\021","A:\\>");
        offset=command("TYPE EDIT.TXT\r","A:\\>");CHECK(strstr(serial+offset,"ONEON\r\nTWO\r\n"));
        printf("CONTROLS %s: highlighted drag selection and saved character paste passed\n",argv[1]);fflush(stdout);
        command("EDIT\r","\033[?25h");editkeys("Z\023");footer("Save as: ");
        editkeys("MCLICK.TXT");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,127,-127);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,16,-127);mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,0,-82); /* x17,row21 */
        screenshot(argv[1],"mouse-dialog");click();footer("Written");
        printf("CONTROLS %s: clicked Save-as OK passed\n",argv[1]);fflush(stdout);
        command("\021","A:\\>");
        command("EDIT MCLICK.TXT\r","\033[?25h");editkeys("X\021");footer("Discard all? Y/N: ");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,127,-127);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,127,-33); /* x31,row10: No */
        click();cell(514,'X');editkeys("\021");footer("Discard all? Y/N: ");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,-112,0);offset=used;click();wait(offset,"A:\\>");
        command("EDIT\r","\033[?25h");editkeys("\017");footer("Open: ");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,127,-127);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,127,-127);mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,32,-82);click();cell(7*256+32,' ');
        command("\021","A:\\>");
        command("EDIT LONG.TXT\r","\033[?25h");
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,-1,0);cell(514+10,'1');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_WHEEL,1,0);cell(514+10,'0');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,8,-32);mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,1,0);
        CHECK(emu_gpio_queue_input(&machine->gpio,INPUT_ADAPTER_MSG_STATUS|
            ((uint32_t)INPUT_ADAPTER_STATUS_INPUT_LOST<<16))==EMU_OK);cycles(5000000);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,16,0);mouse_event(INPUT_ADAPTER_MSG_MOUSE_BTN,0,0);
        cell(515,0x61); /* Lost release must not turn later motion into a drag. */
        command("\021","A:\\>");
    } else if(!strcmp(argv[4],"edit-mouse")) {
        command("EDIT EDIT.TXT\r","\033[?25h");offset=used;
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,-127,127); /* Clamp at origin. */
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,24,-32);click();editkeys("X");
        cell(514+4,'X');cell(514+6,'E');
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,-24,32);click();cell(256,218);
        mouse_event(INPUT_ADAPTER_MSG_MOUSE_MOVE,16,-64);click();footer("Save as: ");
        savekeys("MOUSE.TXT\r",514);preserved(offset);command("\021","A:\\>");
        offset=command("TYPE MOUSE.TXT\r","A:\\>");CHECK(strstr(serial+offset,"ONXE\r\nTWO\r\n"));
        offset=command("TYPE EDIT.TXT\r","A:\\>");CHECK(strstr(serial+offset,"ONE\r\r\nTWO\r\r\n"));
    } else if(!strcmp(argv[4],"edit-normal") || !strcmp(argv[4],"edit-typing")) {
        uint64_t started;unsigned int bytes,i;
        const char* text="abcdefghijklmnop";
        command("EDIT\r","\033[?25h");started=runner.cycles;bytes=used;
        editkeys(text);
        printf("TYPING %s EDIT: 16 chars, %llu cycles, %u serial bytes\n",argv[1],
               (unsigned long long)(runner.cycles-started),used-bytes);fflush(stdout);
        CHECK(runner.cycles-started<UINT64_C(8000000) && used-bytes<4096);
        for(i=0;i<16;++i) CHECK(machine->vera.vram[514+i*2]==(uint8_t)text[i]);
        CHECK(machine->vera.vram[515]==0x61 && machine->vera.vram[1]==0xC0);
        CHECK(machine->vera.vram[3*256+2]==' '); /* EDIT has no vi EOF markers. */
        CHECK(strstr(serial,"\033[37;44m") && strstr(serial,"\033[30;47m"));
        if(!strcmp(argv[4],"edit-typing")) {
            editkeys("\021");footer("Discard all? Y/N: ");command("y","A:\\>");goto finished;
        }
        /* Exercise populated padding, popup restoration, then an empty tail.
         * This is the independent boundary for the Z80 short-row fast path. */
        for(i=0;i<64;++i) editkeys("x");
        editkeys("\034");command("\033[D","\033[?25h");editkeys("\034");
        cell(514+64*2,'x');cell(514+70*2,'x');CHECK(machine->vera.vram[515+64*2]==0x61);
        editkeys("\032");cell(514,' ');cell(514+70*2,' ');editkeys(text);
        editkeys("\rBETA");screenshot(argv[1],"document");command("\023","\033[?25h");
        savekeys("NEW.TXT\r",514);
        editkeys("\025\003\026\032"); /* Copy current line, paste, undo. */
        editkeys("\006");footer("Find: ");editkeys("abc\r!");cell(514,'!');
        savekeys("\023",514);offset=used;editkeys("\017");footer("Open: ");
        editkeys("SECOND.TXT\r");footer("New file");preserved(offset);
        editkeys("SECOND\002");cell(514,'!');
        editkeys("\021");footer("Discard all? Y/N: ");editkeys("n");
        offset=used;editkeys("\034");cell(256,218);screenshot(argv[1],"menu");
        command("\033[B","\033[?25h");command("\033[B","\033[?25h");
        command("\033[A","\033[?25h");editkeys("\034");cell(514,'!');
        CHECK(!strstr(serial+offset,"\033[2J")); /* Menu navigation never clears. */
        editkeys("\034");command("\033[B","\033[?25h");command("\033[B","\033[?25h");
        editkeys("\r");footer("Save as: ");screenshot(argv[1],"dialog");savekeys("COPY.TXT\r",514);
        editkeys("\021");footer("Discard all? Y/N: ");command("y","A:\\>");
        offset=command("TYPE NEW.TXT\r","A:\\>");CHECK(strstr(serial+offset,"!abcdefghijklmnop\r\nBETA"));
        offset=command("TYPE COPY.TXT\r","A:\\>");CHECK(strstr(serial+offset,"!abcdefghijklmnop\r\nBETA"));
    } else if(!strcmp(argv[4],"edit-save-failure")) {
        command("EDIT EDIT.TXT\r","\033[?25h");editkeys("X");
        offset=used;held_cell=514;held_char='X';hold_screen=1;
        editkeys("\023");hold_screen=0;footer("Save failed; buffer retained");preserved(offset);
        cell(514,'X');editkeys("\021");footer("Discard all? Y/N: ");editkeys("n");
        editkeys("\021");footer("Discard all? Y/N: ");command("y","A:\\>");
        offset=command("TYPE EDIT.TXT\r","A:\\>");CHECK(strstr(serial+offset,"ONE\r\r\nTWO\r\r\n"));
    } else if(!strncmp(argv[4],"typing",6)) {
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
        editkeys("OABC\003");cell(0,'A');cell(256,'a');
        editkeys("uglliZ\003");cell(4,'Z');
        editkeys("u");cell(4,'c'); /* Deferred insert and O retain grouped undo. */
        command(":q!\r","A:\\>");
    } else if(!strcmp(argv[4],"extended")) {
        command("VI EDIT.TXT\r","\033[?25h");
        editkeys("/TWO\rg2xu\"ayyG\"apu");
        savekeys(":saveas COPY.TXT\r",0);offset=used;
        editkeys(":e BINARY.DAT\r");
        footer("Load failed; previous buffer retained");
        editkeys(":e SECOND.TXT\r");footer("New file");
        editkeys("iSECOND\003:bn\r");
        cell(0,'O');
        editkeys("2x:q\r");footer("Unsaved changes");
        editkeys(":bd!\r");cell(0,'S');preserved(offset);
        savekeys(":w\r",0);savekeys(":w\r",0); /* Repeated unchanged save still resumes. */
        offset=command(":bd\r","A:\\>");CHECK(strstr(serial+offset,"\033[?1049l"));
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
        editkeys("iX\003");offset=used;held_cell=0;held_char='X';hold_screen=1;
        editkeys(":wq\r");hold_screen=0;
        footer("Save failed; buffer retained");
        preserved(offset);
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
finished:
    CHECK(!machine->mmu.bank_enabled);
    printf("PASS: %s editor %s: scoped workflow and shell recovery\n",argv[1],argv[4]);
    emu_runner_destroy(&runner); emu_machine_destroy(machine); free(machine); return 0;
}
