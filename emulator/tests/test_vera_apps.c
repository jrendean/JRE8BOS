/* Runs unchanged guest apps through ROM/FAT/STAGE0/SYSTEM at 10 MHz.
 * This is an optional acceptance executable, not a CTest requiring guest builds. */
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include "jre8emu/video.h"
#include "jre8emu/host_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s (PC %04X; virtual %.3fs)\n",__FILE__,__LINE__,#c,runner.cpu?emu_cpu_inspect(runner.cpu).pc:0,(double)machine->now/1e9);exit(1);} } while(0)
static emu_machine *machine;
static emu_runner runner;
static char serial[131072]; static unsigned used;
static FILE *capture,*wave;
static unsigned resample,wave_frames;
static uint64_t left_nonzero,right_nonzero;
static const char *prefix;
static void output(void *context,emu_tick tick,uint8_t data)
{
    (void)context; (void)tick;
    CHECK(used+1<sizeof serial); serial[used++]=(char)data;
    CHECK(fputc(data,capture)!=EOF);
}
static void le16(uint8_t *p,unsigned value) { p[0]=(uint8_t)value; p[1]=(uint8_t)(value>>8); }
static void le32(uint8_t *p,unsigned value) { le16(p,value); le16(p+2,value>>16); }
static void audio(void *context,int16_t left,int16_t right)
{
    uint8_t data[4]; (void)context;
    if(left) ++left_nonzero;
    if(right) ++right_nonzero;
    if(!wave) return;
    resample+=24576000; if(resample<25000000) return; resample-=25000000;
    le16(data,(uint16_t)left); le16(data+2,(uint16_t)right);
    CHECK(fwrite(data,1,4,wave)==4); ++wave_frames;
}
static void audio_begin(const char *name)
{
    char path[2048]; uint8_t header[44]={0};
    snprintf(path,sizeof path,"%s-%s.wav",prefix,name); wave=fopen(path,"wbx"); CHECK(wave);
    CHECK(fwrite(header,1,sizeof header,wave)==sizeof header);
    resample=wave_frames=0; left_nonzero=right_nonzero=0;
}
static void audio_end(void)
{
    uint8_t header[44]={0};
    memcpy(header,"RIFF",4); le32(header+4,36+wave_frames*4); memcpy(header+8,"WAVEfmt ",8);
    le32(header+16,16); le16(header+20,1); le16(header+22,2); le32(header+24,48000);
    le32(header+28,192000); le16(header+32,4); le16(header+34,16);
    memcpy(header+36,"data",4); le32(header+40,wave_frames*4);
    CHECK(fseek(wave,0,SEEK_SET)==0 && fwrite(header,1,44,wave)==44 && fclose(wave)==0); wave=NULL;
}
static void cycles(uint64_t count) { CHECK(emu_runner_cycles(&runner,count)==EMU_OK); }
static void wait_text(unsigned offset,const char *text,uint64_t budget)
{
    uint64_t start=runner.cycles;
    while(!strstr(serial+offset,text) && runner.cycles-start<budget) cycles(50000);
    if(!strstr(serial+offset,text)) fprintf(stderr,"Missing '%s' in:\n%s\n",text,serial+offset);
    CHECK(strstr(serial+offset,text));
}
static void type(const char *text)
{
    unsigned i;
    /* Human-paced serial typing: a full-speed paste can overrun the real UART
     * FIFO while the polling shell redraws its line. Do not bypass that FIFO. */
    for(i=0;text[i];++i) {
        CHECK(emu_uart_queue_input(&machine->uart,(const uint8_t *)text+i,1,machine->now)==EMU_OK);
        cycles(200000);
    }
}
static unsigned command(const char *value)
{
    char bytes[256]; unsigned offset=used;
    snprintf(bytes,sizeof bytes,"%s\r",value);
    type(bytes);
    wait_text(offset,"A:\\>",UINT64_C(300000000)); cycles(250000);
    CHECK(!strstr(serial+offset,"ERR:") && !strstr(serial+offset,"FAIL") && !strstr(serial+offset,"not found"));
    printf("PASS: %s\n",value); return offset;
}
static void frame(const char *name)
{
    char path[2048]; FILE *file; unsigned i; uint32_t *pixels=malloc(640*480*sizeof *pixels);
    uint8_t header[54]={0};
    CHECK(pixels); emu_vera_render(&machine->vera,pixels);
    snprintf(path,sizeof path,"%s-%s.bmp",prefix,name); file=fopen(path,"wbx"); CHECK(file);
    memcpy(header,"BM",2); le32(header+2,54+640*480*4); le32(header+10,54); le32(header+14,40);
    le32(header+18,640); le32(header+22,(uint32_t)-480); le16(header+26,1); le16(header+28,32);
    CHECK(fwrite(header,1,54,file)==54);
    for(i=0;i<640*480;++i) {
        uint8_t rgba[4]; le32(rgba,pixels[i]); CHECK(fwrite(rgba,1,4,file)==4);
    }
    CHECK(fclose(file)==0); free(pixels);
}
static void check_asset(const char *root,const char *name,unsigned address,unsigned length)
{
    char path[2048]; uint8_t *bytes=malloc(length); FILE *file;
    CHECK(bytes); snprintf(path,sizeof path,"%s/GAMES/%s",root,name); file=fopen(path,"rb"); CHECK(file);
    CHECK(fread(bytes,1,length,file)==length && fgetc(file)==EOF && fclose(file)==0);
    CHECK(memcmp(bytes,machine->vera.vram+address,length)==0); free(bytes);
}
static void adapter(uint8_t type,uint8_t device,uint8_t lo,uint8_t hi)
{ CHECK(emu_gpio_queue_input(&machine->gpio,type|((uint32_t)device<<8)|((uint32_t)lo<<16)|((uint32_t)hi<<24))==EMU_OK); }
static unsigned sprite_x(void)
{ return machine->vera.vram[0x1fc02]|((machine->vera.vram[0x1fc03]&3u)<<8); }
static unsigned sprite_y(void)
{ return machine->vera.vram[0x1fc04]|((machine->vera.vram[0x1fc05]&3u)<<8); }
static void wait_sprite(unsigned x)
{
    uint64_t start=runner.cycles;
    while(sprite_x()!=x && runner.cycles-start<UINT64_C(5000000)) cycles(10000);
    CHECK(sprite_x()==x);
}
static void wait_position(unsigned x,unsigned y)
{
    uint64_t start=runner.cycles;
    while((sprite_x()!=x || sprite_y()!=y) && runner.cycles-start<UINT64_C(5000000)) cycles(10000);
    if(sprite_x()!=x || sprite_y()!=y) fprintf(stderr,"Position %u,%u; expected %u,%u; queued %u\n",
        sprite_x(),sprite_y(),x,y,machine->gpio.input_count);
    CHECK(sprite_x()==x && sprite_y()==y);
}
int main(int argc,char **argv)
{
    char path[2048]; unsigned offset,i,before_x,before_y; uint64_t frames_before,start;
    const emu_board *board;
    setvbuf(stdout,NULL,_IONBF,0);
    if(argc!=6 && argc!=7) { fputs("Usage: app-tests CPU ROM SDIMAGE STAGED_FOLDER OUTPUT_PREFIX [rev4|r48.156.1]\n",stderr); return 2; }
    board=emu_board_find(argv[1]); if(!board) return 2;
    prefix=argv[5]; machine=malloc(sizeof *machine); if(!machine) return 1;
    emu_machine_init(machine,board);
    CHECK(argc==6 || !strcmp(argv[6],"rev4") || !strcmp(argv[6],"r48.156.1") || !strcmp(argv[6],"installed"));
    CHECK(emu_vera_set_profile(&machine->vera,argc==7 && !strcmp(argv[6],"rev4")?EMU_VERA_REV4:
        (argc==6 || !strcmp(argv[6],"installed")) && board->id==EMU_Z80?EMU_VERA_R48_Z80:EMU_VERA_R48)==EMU_OK);
    CHECK(emu_rom_load(machine,argv[2])==EMU_OK && emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK);
    snprintf(path,sizeof path,"%s.serial",prefix); capture=fopen(path,"wbx"); CHECK(capture);
    machine->uart.output=output; machine->vera.audio.output=audio;
    CHECK(!machine->vera_irq_connected && !machine->uart_irq_connected);
    wait_text(0,"A:\\>",UINT64_C(200000000)); cycles(250000); frame("boot");
    command("LCD CLEAR"); CHECK(machine->gpio.lcd_display==4);
    {
        static const unsigned rows[]={0,0x40,0x14,0x54};
        const char *message="0123456789ABCDEFGHIJabcdefghijklmnopqrstUVWXYZ0123456789ABCDabcdefghijklmnopqrst";
        char lcd_command[128];
        snprintf(lcd_command,sizeof lcd_command,"LCD ECHO %s",message); command(lcd_command);
        CHECK(strlen(message)==80);
        for(i=0;i<4;++i) CHECK(!memcmp(machine->gpio.lcd_ddram+rows[i],message+i*20,20));
        CHECK(machine->gpio.lcd_address==0);
        puts("PASS: unchanged LCD app initializes HD44780 and wraps through all four 20-character rows");
    }
    offset=command("VERA STATUS"); CHECK(strstr(serial+offset,"VERA DC_VIDEO=$"));
    offset=command("VERA PSG STATUS");
    CHECK(machine->vera.profile!=EMU_VERA_REV4?strstr(serial+offset,"56 30 9C 01")!=NULL:strstr(serial+offset,"version register unavailable")!=NULL);
    frames_before=machine->vera.frames; audio_begin("psg-pulse-both");
    offset=command("VERA PSG TEST PULSE BOTH"); audio_end();
    CHECK(strstr(serial+offset,"PSG test: mirror OK") && machine->vera.frames-frames_before>=120);
    CHECK(left_nonzero>1000 && right_nonzero==left_nonzero);
    audio_begin("psg-pulse-left"); offset=command("VERA PSG TEST PULSE LEFT"); audio_end();
    CHECK(strstr(serial+offset,"PSG test: mirror OK") && left_nonzero>1000 && !right_nonzero);
    audio_begin("psg-noise-right"); offset=command("VERA PSG TEST NOISE RIGHT"); audio_end();
    CHECK(strstr(serial+offset,"PSG test: mirror OK") && right_nonzero>1000 && !left_nonzero);
    for(i=0;i<64;++i) CHECK(machine->vera.vram[0x1f9c0+i]==0);
    command("VERA BITMAP BARS"); CHECK(machine->vera.regs[13]==6);
    CHECK(machine->vera.vram[0x10000]==0 && machine->vera.vram[0x10008]==0x11); frame("bitmap-bars");
    command("VERA BITMAP CHECKER"); CHECK(machine->vera.vram[0x10000]==0x44 && machine->vera.vram[0x10008]==0xff); frame("bitmap-checker");
    command("VERA TILE DEMO"); CHECK(machine->vera.regs[13]==0x52 && machine->vera.vram[0x18002]==1); frame("tile-demo");
    command("VERA TILE SCROLL"); CHECK(machine->vera.regs[16]==191 && machine->vera.regs[18]==95); frame("tile-scroll");
    command("VERA RESTORE"); command("VERA SPRITE SHOW 32,48");
    CHECK(sprite_x()==32 && machine->vera.vram[0x1fc04]==48 && (machine->vera.vram[0x1fc06]&12)); frame("sprite");
    command("VERA SPRITE MOVE 64,80"); CHECK(sprite_x()==64 && machine->vera.vram[0x1fc04]==80);
    command("VERA SPRITE HIDE"); CHECK(!(machine->vera.vram[0x1fc06]&12));
    command("VERA WINDOW INSET"); CHECK(machine->vera.composer[1][0]>0); frame("inset");
    command("VERA WINDOW FULL"); CHECK(machine->vera.composer[1][0]==0 && machine->vera.composer[1][1]==160);
    offset=used;
    type("GAMES\\GAME /verify\r");
    start=runner.cycles;
    while(!(machine->vera.regs[13]==6 && (machine->vera.vram[0x1fc06]&12) && machine->vera.vram[0x1fc07]==0x51) &&
          runner.cycles-start<UINT64_C(500000000)) cycles(50000);
    CHECK(machine->vera.regs[13]==6 && (machine->vera.vram[0x1fc06]&12) && machine->vera.vram[0x1fc07]==0x51); cycles(250000);
    check_asset(argv[4],"VBITMAP.BIN",0x10000,38400); check_asset(argv[4],"GAME.SPR",0x1c100,128); check_asset(argv[4],"GAME.PAL",0x1fa00,64);
    CHECK(sprite_x()==152); frame("game");
    adapter(0x12,0,'d',0); wait_sprite(156); frame("game-keyboard");
    adapter(0x20,1,128,0); start=runner.cycles;
    while(sprite_x()<160 && runner.cycles-start<UINT64_C(5000000)) cycles(10000);
    CHECK(sprite_x()>=160); adapter(0x20,1,0,0); cycles(50000); frame("game-snes");
    /* These are guest input acceptance cases, not new emulator device models. */
    cycles(5000000); before_x=sprite_x(); before_y=sprite_y();
    adapter(0x30,5,20,10); wait_position(before_x+20,before_y-10); frame("game-mouse");
    /* GAME consumes at most eight events per frame. Queue more than that so
     * intermediate progress is required without assuming one event per frame. */
    before_x=sprite_x(); before_y=sprite_y();
    for(i=0;i<12;++i) adapter(0x30,5,1,0);
    start=runner.cycles;
    while(sprite_x()==before_x && runner.cycles-start<UINT64_C(5000000)) cycles(1000);
    CHECK(sprite_x()>before_x && sprite_x()<=before_x+8 && sprite_y()==before_y);
    CHECK(machine->gpio.input_count>=3);
    wait_position(before_x+12,before_y); frame("game-mouse-burst");
    before_x=sprite_x(); before_y=sprite_y();
    adapter(0x32,5,1,0); wait_position(before_x,before_y+4);
    adapter(0x32,5,255,0); wait_position(before_x,before_y); frame("game-wheel");
    adapter(0x10,0,0x23,0); adapter(0x12,0,'d',0); start=runner.cycles;
    while(sprite_x()<before_x+12 && runner.cycles-start<UINT64_C(5000000)) cycles(10000);
    CHECK(sprite_x()>=before_x+12); adapter(0x11,0,0x23,0); cycles(5000000);
    before_x=sprite_x(); cycles(5000000); CHECK(sprite_x()==before_x); frame("game-key-release");
    adapter(0x10,0,0x74,1); start=runner.cycles;
    while(sprite_x()==before_x && runner.cycles-start<UINT64_C(5000000)) cycles(10000);
    CHECK(sprite_x()>before_x); adapter(0x7f,0,1,0); cycles(5000000);
    before_x=sprite_x(); cycles(5000000); CHECK(sprite_x()==before_x); frame("game-input-loss");
    adapter(0x10,0,0x74,1); adapter(0x11,0,0x74,1); adapter(0x12,0,'x',0);
    start=runner.cycles;
    while(sprite_x()==before_x && runner.cycles-start<UINT64_C(5000000)) cycles(10000);
    CHECK(sprite_x()>before_x); cycles(5000000); before_x=sprite_x();
    cycles(5000000); CHECK(sprite_x()==before_x); frame("game-short-tap");
    /* The Z80 resident clear redraws the entire 128x64 text map through port
     * functions before printing its exit result. Allow the same bound used for
     * VERA RESTORE rather than treating one second as a hardware deadline. */
    adapter(0x20,1,8,0); wait_text(offset,"Verify: assets, mode and sprite readback OK",UINT64_C(300000000));
    wait_text(offset,"A:\\>",UINT64_C(300000000)); cycles(250000);
    CHECK(strstr(serial+offset,"GAME: returned to text console") && machine->vera.regs[13]==0x60);
    frame("restored"); printf("PASS: GAME /verify assets/display, shared input, mouse burst cadence, short taps, release/loss recovery and text restore\n");
    CHECK(fclose(capture)==0); emu_runner_destroy(&runner); emu_machine_destroy(machine); free(machine);
    return 0;
}
