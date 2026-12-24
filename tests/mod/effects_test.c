#include "../../src/apps/utils/app_mod.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char file[2140];
static app_mod_song song;
static const unsigned char rates[]={1,8,16,20,32,128},fines[]={0,5,8};
static const unsigned int periods[]={28,255,256,428,4095};
#ifdef MOD_FX_Z80_TEST
volatile unsigned int mod_fx_test_failure;
volatile unsigned char mod_fx_test_finished;
void mod_fx_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_fx_test_failure=__LINE__;mod_fx_test_stop();}} while(0)
#endif
static unsigned char read_file(unsigned long at,unsigned char* data,unsigned int n) {
    if(at>sizeof file || n>sizeof file-at) return 0;
    memcpy(data,file+(unsigned int)at,n);return 1;
}
static void event(unsigned char row,unsigned char c,unsigned int note,unsigned char instrument,unsigned char effect,unsigned char p) {
    unsigned int at=1084+(unsigned int)row*16+c*4;
    file[at]=(unsigned char)((instrument&16)<<4)|(unsigned char)(note>>8);
    file[at+1]=(unsigned char)note;file[at+2]=(instrument<<4)|effect;file[at+3]=p;
}
static void fixture(void) {
    memset(file,0,sizeof file);memcpy(file+1080,"M.K.",4);file[950]=1;
    file[43]=16;file[45]=64;file[49]=16;event(7,0,0,0,15,0);
}
static void open_song(void) {assert(app_mod_open(&song,sizeof file,8,read_file));}
static unsigned char write_file(unsigned long at,const unsigned char* data,unsigned int count) {
    if(at>sizeof file || count>sizeof file-at) return 0;
    memcpy(file+(unsigned int)at,data,count);return 1;
}
static void ticks(unsigned char n) {while(n--) assert(app_mod_tick(&song,read_file));}
static void run(void) {
    unsigned char i,r,p,f;unsigned long expected;
    fixture();file[44]=5;event(0,0,428,1,0,0);open_song();ticks(1);
    assert(song.sample[0].tuned_factor==(297535UL*4247+2048)/4096);
    assert(song.voice[0].step==(song.sample[0].tuned_factor+214)/428);
    fixture();file[44]=5;event(0,0,428,1,0,0);
    assert(app_mod_open(&song,sizeof file,1,read_file));ticks(1);
    assert(song.sample[0].tuned_factor==2468028UL && song.voice[0].step==5766);
    fixture();event(0,0,428,1,0,0);event(0,3,0,0,15,3);
    event(1,0,400,0,3,7);event(2,0,0,0,3,0);open_song();ticks(3);
    song.voice[0].phase=1234;song.voice[0].position=17;song.voice[0].cache_valid=1;
    ticks(1);assert(song.channel[0].period==428 && song.channel[0].target==400 && song.channel[0].slide==7);
    assert(song.voice[0].phase==1234 && song.voice[0].position==17 && song.voice[0].cache_valid);
    ticks(1);assert(song.channel[0].period==421);ticks(1);assert(song.channel[0].period==414);
    ticks(1);assert(song.channel[0].period==414 && song.channel[0].slide==7);
    ticks(1);assert(song.channel[0].period==407);ticks(1);assert(song.channel[0].period==400 && !song.channel[0].target);
    assert(song.voice[0].phase==1234 && song.voice[0].position==17);
    fixture();event(0,0,400,1,0,0);event(0,3,0,0,15,3);event(1,0,410,0,3,9);
    open_song();ticks(4);assert(song.channel[0].period==400);
    ticks(1);assert(song.channel[0].period==409);ticks(1);assert(song.channel[0].period==410);
    /* Nibble memory, default sine phase and restoring the unmodulated pitch. */
    fixture();event(0,0,428,1,4,0x24);event(1,0,0,0,4,0);
    event(2,0,0,0,4,0x50);event(3,0,0,0,4,3);event(4,0,428,1,0,0);
    open_song();ticks(1);assert(song.voice[0].step==695 && !song.channel[0].phase);
    ticks(1);assert(song.voice[0].step==695 && song.channel[0].phase==8);
    ticks(1);assert(song.channel[0].period==428 && song.voice[0].step==(297535UL+214)/429);
    ticks(3);ticks(1);assert(song.channel[0].vibrato==0x24 && song.voice[0].step==695);
    ticks(5);ticks(1);assert(song.channel[0].vibrato==0x54);
    ticks(5);ticks(1);assert(song.channel[0].vibrato==0x53);
    ticks(5);ticks(1);assert(!song.channel[0].phase && song.voice[0].step==695);
    fixture();event(0,0,28,1,4,0xFF);open_song();ticks(1);
    song.channel[0].phase=192;ticks(1);assert(song.channel[0].period==28 && song.voice[0].step==65535U);
    /* Fine volume changes occur at tick zero, clamp and never restart data. */
    fixture();file[45]=60;event(0,0,428,1,14,0xAF);event(1,0,0,0,14,0xB2);
    event(2,0,0,0,14,0xBF);open_song();ticks(1);assert(song.voice[0].volume==64);
    ticks(5);assert(song.voice[0].volume==64);ticks(1);assert(song.voice[0].volume==62);
    ticks(5);song.voice[0].volume=2;ticks(1);assert(!song.voice[0].volume);
    /* EE2 holds the row for three complete cycles, without retriggering notes.
     * Fine volume on another channel repeats on each held tick-zero. */
    fixture();file[45]=20;event(0,0,0,0,14,0xE2);event(0,1,428,1,14,0xA1);
    event(0,3,0,0,15,3);event(1,0,0,0,15,0);open_song();ticks(1);
    assert(song.voice[1].volume==21);song.voice[1].phase=777;song.voice[1].position=9;
    ticks(2);assert(song.row==0 && song.delayed);ticks(1);assert(song.voice[1].volume==22);
    ticks(2);ticks(1);assert(song.voice[1].volume==23);ticks(2);
    assert(song.row==1 && !song.delayed && song.voice[1].phase==777 && song.voice[1].position==9);
    assert(!app_mod_tick(&song,read_file) && song.ended);
    for(i=0;i<16;++i) if(i!=10 && i!=11 && i!=14) {
        fixture();event(0,0,0,0,14,i<<4);assert(!app_mod_open(&song,sizeof file,8,read_file));
    }
    /* Independent wide division covers the short-width fast path, rounding,
     * saturation and cache keys across native/SDK rates and preparation. */
    for(r=0;r<sizeof rates;++r) for(p=0;p<5;++p) for(f=0;f<sizeof fines;++f) for(i=0;i<2;++i) {
        fixture();file[44]=fines[f];event(0,0,periods[p],1,0,0);
        assert(app_mod_open(&song,sizeof file,rates[r],read_file));
        if(i) assert(app_mod_prepare(&song,read_file,write_file,0));
        ticks(1);expected=(song.sample[0].tuned_factor+periods[p]/2)/(unsigned long)periods[p];
        assert(song.voice[0].step==(expected>65535UL?65535U:(unsigned int)expected));
    }
    fixture();file[74]=5;file[75]=64;
    event(0,0,428,1,0,0);event(0,3,0,0,15,1);event(1,0,428,2,0,0);
    open_song();ticks(1);ticks(1);
    assert(song.voice[0].step==(song.sample[1].tuned_factor+214)/428);
}
#ifdef MOD_FX_Z80_TEST
void system_main(void){run();mod_fx_test_finished=1;mod_fx_test_stop();}
#else
int main(void){run();puts("PASS: tone slide, vibrato memory, fine volume and delayed rows");return 0;}
#endif
