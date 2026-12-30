#include "../../src/apps/utils/app_mod.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char file[2149];
static app_mod_song song;
#ifdef MOD_ENGINE_Z80_TEST
volatile unsigned int mod_engine_test_failure;
volatile unsigned char mod_engine_test_finished;
void mod_engine_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_engine_test_failure=__LINE__;mod_engine_test_stop();}} while(0)
#endif
static unsigned char read_file(unsigned long at,unsigned char* out,unsigned int n) {
    if(at+n>sizeof file) return 0;memcpy(out,file+(unsigned int)at,n);return 1;
}
static unsigned char write_file(unsigned long at,const unsigned char* in,unsigned int n) {
    if(at+n>sizeof file) return 0;memcpy(file+(unsigned int)at,in,n);return 1;
}
static unsigned char cancel_prepare(void) {return 1;}
/* Sparse virtual file: patterns exceed 64 KiB; source samples are mapped to the
 * small fixture buffer. Exercises wide arithmetic without a host-sized array. */
static unsigned char read_wide(unsigned long at,unsigned char* out,unsigned int n) {
    if(at<2108UL) return read_file(at,out,n);
    if(at>=67644UL && at+n<=67676UL) return read_file(2108UL+at-67644UL,out,n);
    memset(out,0,n);return 1;
}
static unsigned char write_wide(unsigned long at,const unsigned char* in,unsigned int n) {
    if(at<67644UL || at+n>67676UL) return 0;
    return write_file(2108UL+at-67644UL,in,n);
}
static void fixture(void) {
    unsigned char i;
    memset(file,0,sizeof file);memcpy(file+1080,"M.K.",4);file[950]=1;
    file[43]=16;file[45]=64;file[49]=16;
    for(i=0;i<4;++i) {file[1084+i*4]=1;file[1085+i*4]=0xAC;file[1086+i*4]=0x10;}
    file[1102]=15; /* Row one, F00 stops after the six initial ticks. */
    for(i=0;i<32;++i) file[2108+i]=(unsigned char)(i*8);
}
static void run(void) {
    unsigned char i,j,original[32];unsigned int total=0;int sum;
    fixture();assert(app_mod_open(&song,sizeof file,8,read_file));
    for(i=0;i<6;++i) total+=app_mod_tick(&song,read_file);
    assert(total==366 && song.voice[0].active && song.voice[0].step==695);
    assert(!app_mod_tick(&song,read_file) && song.ended);
    fixture();file[1087]=0x37;file[1102]=12;file[1103]=32;
    assert(app_mod_open(&song,sizeof file,8,read_file));
    for(i=0;i<6;++i) assert(app_mod_tick(&song,read_file));
    assert(song.voice[0].step!=695);
    assert(app_mod_tick(&song,read_file) && song.voice[0].step==695 && song.voice[0].volume==32);
    fixture();file[1086]=0x17;assert(!app_mod_open(&song,sizeof file,8,read_file)); /* Unsupported tremolo. */
    fixture();file[45]=65;assert(!app_mod_open(&song,sizeof file,8,read_file));
    fixture();file[49]=17;assert(!app_mod_open(&song,sizeof file,8,read_file)); /* Loop exceeds sample. */
    fixture();assert(!app_mod_open(&song,2139,8,read_file));
    fixture();file[1080]='X';assert(!app_mod_open(&song,sizeof file,8,read_file));
    fixture();file[1086]=0x1F;file[1087]=3;assert(app_mod_open(&song,sizeof file,8,read_file));
    total=0;for(i=0;i<3;++i) total+=app_mod_tick(&song,read_file);
    assert(total==183 && !app_mod_tick(&song,read_file));
    fixture();file[1086]=0x1F;file[1087]=250;assert(app_mod_open(&song,sizeof file,8,read_file));
    assert(app_mod_tick(&song,read_file)==30); /* Tempo, not CPU speed. */
    fixture();file[1086]=0x19;file[1087]=1;assert(app_mod_open(&song,sizeof file,8,read_file));
    assert(app_mod_tick(&song,read_file) && !song.voice[0].active); /* Offset past end. */
    fixture();assert(app_mod_open(&song,sizeof file,8,read_file));
    assert(app_mod_prepare(&song,read_file,write_file,0));
#if APP_MOD_PREPARE_SHIFT == 2
    assert(song.sample[0].length==8 && song.sample[0].loop_length==8 && song.sample_shift==2);
    assert(file[2108]==12 && file[2109]==44 && file[2112]==140);
    assert(app_mod_tick(&song,read_file) && song.voice[0].step==174);
#elif APP_MOD_PREPARE_SHIFT == 1
    assert(song.sample[0].length==16 && song.sample[0].loop_length==16 && song.sample_shift==1);
    assert(file[2108]==4 && file[2109]==20);
    assert(app_mod_tick(&song,read_file) && song.voice[0].step==348);
#else
    assert(song.sample[0].length==32 && song.sample[0].loop_length==32 && !song.sample_shift);
    assert(!file[2108] && file[2109]==8);
    assert(app_mod_tick(&song,read_file) && song.voice[0].step==695);
#endif
#if APP_MOD_PREPARE_SHIFT
    assert(!app_mod_prepare(&song,read_file,write_file,0));
#endif
    /* Rewind dynamic effects/voices only, keeping the prepared source and
     * cache addresses. The first tick must be identical to a fresh start. */
    song.tempo=200;song.speed=1;song.order=127;song.row=63;
    song.ended=song.error=song.delay=song.delayed=1;
    song.tick_fraction=100;song.channel[0].slide=17;
    song.voice[0].cache[0]=99;
    app_mod_restart(&song);
    assert(song.tempo==125 && song.speed==6 && !song.order && !song.row);
    assert(!song.ended && !song.error && !song.delay && !song.delayed && !song.tick_fraction);
    assert(!song.channel[0].slide && !song.voice[0].active && song.voice[0].cache[0]==99);
    assert(song.sample_shift==APP_MOD_PREPARE_SHIFT && song.sample[0].source==2108UL);
    assert(app_mod_tick(&song,read_file) && song.voice[0].step==(APP_MOD_PREPARE_SHIFT?(696U>>APP_MOD_PREPARE_SHIFT):695U));
    fixture();
    for(i=0;i<32;++i) file[2108+i]=original[i]=(unsigned char)(i*73+128);
    assert(app_mod_open(&song,sizeof file,8,read_file));
    assert(app_mod_prepare(&song,read_file,write_file,0));
    for(i=0;i<(32>>APP_MOD_PREPARE_SHIFT);++i) {
        sum=0;
        for(j=0;j<(1<<APP_MOD_PREPARE_SHIFT);++j) sum+=(signed char)original[(i<<APP_MOD_PREPARE_SHIFT)+j];
        assert(file[2108+i]==(unsigned char)(sum/(1<<APP_MOD_PREPARE_SHIFT)));
    }
    fixture();assert(app_mod_open(&song,sizeof file,8,read_file));
    assert(!app_mod_prepare(&song,read_file,write_file,cancel_prepare) && !file[2108]);
    fixture();assert(app_mod_open(&song,sizeof file,6,read_file));
    total=0;for(i=0;i<6;++i) total+=app_mod_tick(&song,read_file);
    assert(total==274 && song.voice[0].step==927);
    fixture();file[1079]=64;
    assert(app_mod_open(&song,67685UL,8,read_wide));
    assert(song.sample[0].source==67644UL);
    assert(app_mod_prepare(&song,read_wide,write_wide,0));
#if APP_MOD_PREPARE_SHIFT == 2
    assert(file[2108]==12 && app_mod_tick(&song,read_wide));
    assert(song.voice[0].source==67644UL && song.voice[0].end==8);
#elif APP_MOD_PREPARE_SHIFT == 1
    assert(file[2108]==4 && app_mod_tick(&song,read_wide));
    assert(song.voice[0].source==67644UL && song.voice[0].end==16);
#else
    assert(!file[2108] && app_mod_tick(&song,read_wide));
    assert(song.voice[0].source==67644UL && song.voice[0].end==32);
#endif
    fixture();file[73]=4;file[75]=64;
    memset(file+2140,64,4);memset(file+2144,192,4);
    assert(app_mod_open(&song,sizeof file,8,read_file));
    assert(song.sample[1].source==2140UL);
    assert(app_mod_prepare(&song,read_file,write_file,0));
#if APP_MOD_PREPARE_SHIFT == 2
    assert(song.sample[1].source==2116UL && song.sample[1].length==2);
    assert(file[2116]==64 && file[2117]==192 && song.sample[30].source==2118UL);
#elif APP_MOD_PREPARE_SHIFT == 1
    assert(song.sample[1].source==2124UL && song.sample[1].length==4);
    assert(file[2124]==64 && file[2125]==64 && file[2126]==192 && file[2127]==192);
    assert(song.sample[30].source==2128UL);
#else
    assert(song.sample[1].source==2140UL && song.sample[1].length==8);
    assert(song.sample[30].source==2148UL && file[2140]==64 && file[2144]==192);
#endif
}
#ifdef MOD_ENGINE_Z80_TEST
void system_main(void){run();mod_engine_test_finished=1;mod_engine_test_stop();}
#else
int main(void){run();puts("PASS: MOD validation, notes, timing, stop, offset and malformed input");return 0;}
#endif
