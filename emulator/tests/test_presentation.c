#include "jre8emu/video.h"
#include "jre8emu/lcd.h"
#include "jre8emu/host_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)
static void color(emu_vera *v,unsigned index,unsigned rgb)
{
    v->vram[0x1fa00+index*2]=(uint8_t)rgb;
    v->vram[0x1fa01+index*2]=(uint8_t)(rgb>>8);
}
static void test_video(void)
{
    emu_vera *v=malloc(sizeof *v),*before=malloc(sizeof *v);
    uint32_t *pixels=malloc(640*480*sizeof *pixels);
    CHECK(v && before && pixels); emu_vera_init(v);
    color(v,0,0); color(v,1,0xf00); color(v,2,0x0f0); color(v,3,0x00f);
    v->composer[0][0]=0x11;
    v->regs[13]=0; v->regs[14]=0; v->regs[15]=0x20; /* font at 4000, 32x32 map */
    v->vram[0]=1; v->vram[1]=0x21; v->vram[0x4008]=0x80;
    memcpy(before,v,sizeof *v); emu_vera_render(v,pixels);
    CHECK(pixels[0]==0xff0000 && pixels[1]==0x00ff00 && pixels[640]==0x00ff00);
    CHECK(memcmp(before,v,sizeof *v)==0); /* Inspection cannot mutate ports or device state. */
    v->composer[0][1]=64; emu_vera_render(v,pixels);
    CHECK(pixels[0]==0xff0000 && pixels[1]==0xff0000 && pixels[2]==0x00ff00);
    v->composer[0][1]=128; v->composer[1][0]=1; v->composer[0][3]=3;
    emu_vera_render(v,pixels); CHECK(pixels[0]==0x0000ff && pixels[4]==0xff0000);
    v->composer[1][0]=0;
    v->regs[13]=0x08; color(v,0x21,0xfff); emu_vera_render(v,pixels);
    CHECK(pixels[0]==0xffffff && pixels[1]==0);
    /* Packed 2bpp tile and horizontal/vertical flip, palette offset. */
    v->regs[13]=1; v->vram[0]=0; v->vram[1]=0x10; v->vram[0x4000]=0x40;
    color(v,17,0xf00); emu_vera_render(v,pixels); CHECK(pixels[0]==0xff0000 && pixels[1]==0);
    v->vram[1]=0x1c; emu_vera_render(v,pixels); CHECK(pixels[7*640+7]==0xff0000 && pixels[0]==0);
    /* Bitmap data ignores tile map and scroll positions. */
    v->regs[13]=6; v->regs[17]=1; v->vram[0x4000]=0x10;
    emu_vera_render(v,pixels); CHECK(pixels[0]==0xff0000 && pixels[1]==0);
    /* Eight-bit pixels >=16 do not receive palette offset. */
    v->regs[13]=7; v->vram[0x4000]=0x21;
    emu_vera_render(v,pixels); CHECK(pixels[0]==0xffffff);
    /* The 1bpp bitmap bypasses the palette offset, even when it is nonzero. */
    v->regs[13]=4; v->vram[0x4000]=0x80; color(v,17,0x0f0);
    emu_vera_render(v,pixels); CHECK(pixels[0]==0xff0000 && pixels[1]==0);
    v->regs[13]=7; v->vram[0x4000]=0x21;
    /* Equal-depth overlapping sprites: lower index wins. */
    v->composer[0][0]=0x41;
    v->vram[0x1fc00]=0x80; v->vram[0x1fc06]=12; v->vram[0x1000]=0x20;
    v->vram[0x1fc08]=0x81; v->vram[0x1fc0e]=12; v->vram[0x1020]=0x30;
    emu_vera_render(v,pixels); CHECK(pixels[0]==0x00ff00);
    v->vram[0x1fc06]=13; emu_vera_render(v,pixels); CHECK(pixels[7]==0x00ff00);
    v->vram[0x1fc0e]=0; /* Disable the second sprite for layer-depth checks. */
    v->composer[0][0]=0x51; v->vram[0x1fc06]=4;
    emu_vera_render(v,pixels); CHECK(pixels[0]==0xffffff); /* layer in front */
    v->vram[0x1fc06]=12; emu_vera_render(v,pixels); CHECK(pixels[0]==0x00ff00);
    v->composer[0][0]=0; emu_vera_render(v,pixels); CHECK(pixels[0]==0);
    emu_sd_close(&v->card); free(pixels); free(before); free(v);
}
static uint32_t pop(emu_host_input *in)
{
    uint32_t packet; CHECK(in->count); packet=in->packets[in->head];
    in->head=(in->head+1)%EMU_HOST_INPUT_CAPACITY; --in->count; return packet;
}
static void test_input(void)
{
    emu_host_input in={0}; emu_gpio g; unsigned i;
    CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK);
    CHECK(pop(&in)==0x001c0010 && pop(&in)==0x00610012);
    CHECK(emu_host_key(&in,0x1c,false,false)==EMU_OK && pop(&in)==0x001c0011 && !in.count);
    CHECK(emu_host_key(&in,0x12,false,true)==EMU_OK);
    CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK);
    CHECK(pop(&in)==0x001c0010 && pop(&in)==0x00410012);
    CHECK(emu_host_key(&in,0x1c,false,false)==EMU_OK && pop(&in)==0x001c0011);
    CHECK(emu_host_key(&in,0x12,false,false)==EMU_OK);
    CHECK(emu_host_key(&in,0x14,false,true)==EMU_OK);
    CHECK(emu_host_key(&in,0x21,false,true)==EMU_OK);
    CHECK(pop(&in)==0x00210010 && pop(&in)==0x00030012);
    emu_host_release(&in); CHECK(!in.held[0x14] && pop(&in)==0x0001007f && pop(&in)==0x00210011 && !in.count);
    CHECK(emu_host_key(&in,0x6b,true,true)==EMU_OK);
    CHECK(pop(&in)==0x016b0010 && pop(&in)==0x00010013);
    CHECK(emu_host_key(&in,0x6b,true,false)==EMU_OK && pop(&in)==0x016b0011);
    CHECK(emu_host_mouse(&in,130,-1,1)==EMU_OK);
    CHECK(pop(&in)==0x00010531 && pop(&in)==0xff7f0530 && pop(&in)==0x00030530);
    CHECK(emu_host_snes(&in,3,0x0811)==EMU_OK && pop(&in)==0x08110420);
    emu_host_release(&in); CHECK(pop(&in)==0x0001007f && pop(&in)==0x00000531 && pop(&in)==0x00000420);
    CHECK(emu_host_snes(&in,4,0)==EMU_INVALID);
    for(i=0;i<EMU_HOST_INPUT_CAPACITY;++i) CHECK(emu_host_key(&in,5,false,true)==EMU_OK);
    CHECK(emu_host_key(&in,5,false,true)==EMU_OVERFLOW && in.overflow==1);
    emu_host_release(&in); CHECK(in.count==2 && pop(&in)==0x0001007f && pop(&in)==0x00050011);
    emu_gpio_init(&g);
    for(i=0;i<20;++i) CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK);
    emu_host_input_drain(&in,&g); CHECK(g.input_count==15 && in.count==25);
    CHECK(g.input[0]==0x001c0010 && g.input[1]==0x00610012);
    /* Little-endian host packets, not a UART shortcut. Typematic makes retain
     * their raw events; releasing focus must release the held printable key. */
    emu_host_release(&in); CHECK(pop(&in)==0x0001007f && pop(&in)==0x001c0011 && !in.count);
    CHECK(emu_host_key(&in,0x12,true,true)==EMU_OK && !in.count);
    CHECK(emu_host_key(&in,0x12,true,false)==EMU_OK && !in.count);
    /* Focus loss discards a pending break whose host-held bit is already clear. */
    CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK);
    CHECK(pop(&in)==0x001c0010 && pop(&in)==0x00610012);
    CHECK(emu_host_key(&in,0x1c,false,false)==EMU_OK);
    emu_host_release(&in); CHECK(pop(&in)==0x0001007f && !in.count);
    memset(&in,0,sizeof in); emu_gpio_init(&g);
    for(i=0;i<EMU_HOST_INPUT_CAPACITY;++i) CHECK(emu_host_key(&in,5,false,true)==EMU_OK);
    CHECK(emu_host_key(&in,0x1c,false,false)==EMU_OVERFLOW);
    CHECK(emu_host_mouse(&in,0,0,1)==EMU_OVERFLOW);
    CHECK(emu_host_snes(&in,1,0x401)==EMU_OVERFLOW);
    {
        static const uint32_t expected[]={0x0001007f,0x00050010,0x00010531,
            0x00000120,0x04010220,0x00000320,0x00000420};
        unsigned replay=0; bool lost=false;
        do {
            emu_host_input_drain(&in,&g);
            while(g.input_count) {
                uint32_t packet=g.input[g.input_head];
                g.input_head=(g.input_head+1)&15; --g.input_count;
                if(packet==0x0001007f) lost=true;
                if(lost) { CHECK(replay<sizeof expected/sizeof *expected); CHECK(packet==expected[replay++]); }
            }
        } while(in.count || in.lost);
        CHECK(lost && replay==sizeof expected/sizeof *expected && in.overflow==3);
    }
}
typedef struct { int16_t samples[32][2]; unsigned count; } audio_log;
static void record_audio(void *context,int16_t left,int16_t right)
{
    audio_log *log=context; CHECK(log->count<32);
    log->samples[log->count][0]=left; log->samples[log->count++][1]=right;
}
static void test_audio(void)
{
    emu_audio a,b; audio_log log={0}; uint8_t psg[64]={0}; unsigned i;
    emu_audio_init(&a,0); a.output=record_audio; a.output_context=&log;
    psg[1]=128; psg[2]=127; psg[3]=63; /* pulse, period 4 samples, left only */
    CHECK(emu_audio_advance(&a,20479,psg)==EMU_OK && log.count==0);
    CHECK(emu_audio_advance(&a,81920,psg)==EMU_OK && log.count==4);
    CHECK(log.samples[0][0]==1022 && log.samples[1][0]==1022);
    CHECK(log.samples[2][0]==-1024 && log.samples[3][0]==-1024 && log.samples[0][1]==0);
    CHECK(a.phase[0]==0 && a.samples==4);
    psg[2]=0; CHECK(emu_audio_advance(&a,102400,psg)==EMU_OK && a.phase[0]==0 && log.samples[4][0]==0);
    memset(psg,0,sizeof psg); emu_audio_init(&a,0); memset(&log,0,sizeof log);
    a.output=record_audio; a.output_context=&log;
    CHECK(emu_audio_status(&a)==64);
    for(i=0;i<4097;++i) emu_audio_write(&a,0x40);
    CHECK(a.count==4095 && emu_audio_status(&a)==128);
    emu_audio_control(&a,0x8f); CHECK(a.count==0 && emu_audio_status(&a)==0x4f);
    emu_audio_write(&a,0x40); emu_audio_write(&a,0xc0); a.rate=64;
    CHECK(emu_audio_advance(&a,81920,psg)==EMU_OK);
    CHECK(log.samples[0][0]==0 && log.samples[1][0]==8192 && log.samples[1][1]==8192);
    CHECK(log.samples[2][0]==8192 && log.samples[3][0]==0 && a.count==0);
    emu_audio_init(&a,0); memset(&log,0,sizeof log); a.output=record_audio; a.output_context=&log;
    emu_audio_control(&a,0x3f); a.rate=128;
    emu_audio_write(&a,0); emu_audio_write(&a,0x40); emu_audio_write(&a,0); emu_audio_write(&a,0xc0);
    emu_audio_write(&a,0); /* One unread byte lets FETCH reach DONE. */
    CHECK(emu_audio_advance(&a,20480,psg)==EMU_OK);
    CHECK(log.samples[0][0]==8192 && log.samples[0][1]==-8192);
    emu_audio_write(&a,1); /* partial stereo frame is discarded, not underflowed */
    CHECK(emu_audio_advance(&a,40960,psg)==EMU_OK && a.count==0 && log.samples[1][0]==0);
    emu_audio_init(&a,0); emu_audio_init(&b,0);
    psg[0]=0xff; psg[1]=0xff; psg[2]=0xff; psg[3]=0xff;
    CHECK(emu_audio_advance(&a,204800,psg)==EMU_OK);
    for(i=1;i<=10;++i) CHECK(emu_audio_advance(&b,i*20480,psg)==EMU_OK);
    CHECK(a.lfsr==b.lfsr && a.samples==b.samples && a.phase[0]==b.phase[0] && a.noise[0]==b.noise[0]);
    /* Independent serial clock fixture: reset seed 1, clock the rev4 shift
     * registers through 1542 and 1632 edges. Both voices wrap on frame 3. */
    memset(psg,0,sizeof psg); emu_audio_init(&a,0); memset(&log,0,sizeof log);
    a.output=record_audio; a.output_context=&log;
    psg[0]=psg[1]=psg[3]=psg[60]=psg[61]=psg[63]=255;
    psg[2]=127; psg[62]=191; /* Channel 0 left, channel 15 right. */
    CHECK(emu_audio_advance(&a,61440,psg)==EMU_OK);
    CHECK(a.noise[0]==823 && a.noise[15]==535);
    CHECK(log.samples[2][0]==-1024 && log.samples[2][1]==-1024);
    CHECK(emu_audio_advance(&a,81920,psg)==EMU_OK);
    CHECK(log.samples[3][0]==622 && log.samples[3][1]==46);
    /* Same independently specified input matrix as the optional RTL fixture:
     * zero through eight FIFO bytes in each width/channel format. */
    for(unsigned mode=0;mode<4;++mode) for(unsigned count=0;count<=8;++count) {
        unsigned needed=(mode&2?2u:1u)*(mode&1?2u:1u);
        int32_t left=0,right=0;
        memset(psg,0,sizeof psg); emu_audio_init(&a,0);
        emu_audio_control(&a,(uint8_t)(15+((mode&1)?16:0)+((mode&2)?32:0)));
        a.rate=128;
        for(i=0;i<count;++i) emu_audio_write(&a,(uint8_t)(0x40+i));
        CHECK(emu_audio_advance(&a,20480,psg)==EMU_OK);
        if(count>needed) {
            left=mode&2?0x4140:0x4000;
            right=mode&1?(mode&2?0x4342:0x4100):left;
        }
        CHECK(a.pcm_left==left && a.pcm_right==right && a.count==(count>needed?count-needed:0));
    }
}
static void test_lcd(void)
{
    emu_gpio g,before; uint8_t dots[8]; unsigned i;
    emu_gpio_init(&g); g.lcd_function=8; g.lcd_display=4; g.lcd_ddram[0]='A';
    before=g; emu_lcd_cell(&g,0,0,dots);
    CHECK(dots[0]==14 && dots[1]==17 && dots[4]==31 && dots[7]==0);
    CHECK(!memcmp(&g,&before,sizeof g));
    g.lcd_ddram[0x54+19]=9; g.lcd_cgram[8]=17; g.lcd_cgram[15]=4;
    emu_lcd_cell(&g,19,3,dots); CHECK(dots[0]==17 && dots[7]==4);
    g.lcd_ddram[0x54+19]=1; emu_lcd_cell(&g,19,3,dots); CHECK(dots[0]==17 && dots[7]==4);
    g.lcd_display=6; emu_lcd_cell(&g,0,0,dots); CHECK(dots[7]==31);
    g.lcd_address=0x54+19; emu_lcd_cell(&g,0,0,dots); CHECK(dots[7]==0);
    emu_lcd_cell(&g,19,3,dots); CHECK(dots[7]==31);
    g.lcd_cgram_mode=true; emu_lcd_cell(&g,19,3,dots); CHECK(dots[7]==4);
    g.lcd_cgram_mode=false; g.lcd_display=5; g.now=379259258;
    emu_lcd_cell(&g,19,3,dots); CHECK(dots[0]==17);
    g.now=379259259; emu_lcd_cell(&g,19,3,dots);
    for(i=0;i<8;++i) CHECK(dots[i]==31);
    g.now=758518518; emu_lcd_cell(&g,19,3,dots); CHECK(dots[0]==17);
    g.lcd_display=3; emu_lcd_cell(&g,19,3,dots);
    for(i=0;i<8;++i) CHECK(dots[i]==0);
    g.lcd_display=4; emu_lcd_cell(&g,20,0,dots);
    for(i=0;i<8;++i) CHECK(dots[i]==0);
    emu_lcd_cell(&g,0,4,dots); for(i=0;i<8;++i) CHECK(dots[i]==0);
    g.lcd_shift=1; g.lcd_ddram[1]='A';
    emu_lcd_cell(&g,0,0,dots); CHECK(dots[0]==14 && dots[4]==31);
    g.lcd_shift=39; g.lcd_ddram[39]='A';
    emu_lcd_cell(&g,0,0,dots); CHECK(dots[0]==14);
    {
        uint8_t full[11];
        g.lcd_shift=0; g.lcd_function=4; g.lcd_display=6;
        g.lcd_ddram[0]=2; g.lcd_cgram[16]=7; g.lcd_cgram[25]=21; g.lcd_address=0;
        CHECK(emu_lcd_cell_rows(&g,0,0,full)==11);
        CHECK(full[0]==7 && full[9]==21 && full[10]==31);
        g.lcd_ddram[0]=3; CHECK(emu_lcd_cell_rows(&g,0,0,full)==11 && full[9]==21);
        CHECK(emu_lcd_cell_rows(&g,0,1,full)==11);
        for(i=0;i<11;++i) CHECK(full[i]==0);
    }
    puts("PASS: LCD dot rows, 20x4 addressing, CGRAM aliases, cursor, virtual-time blink and display-off");
}
int main(void)
{
    test_video(); test_input(); test_audio(); test_lcd();
    puts("PASS: VERA text/tiles/bitmap/palette/scale/crop/sprite priority; adapter keys/mouse/four SNES/focus release/backpressure");
    puts("PASS: PSG phase/routing/volume and PCM rate/FIFO/mono/stereo/signed samples; headless audio progression");
    return 0;
}
