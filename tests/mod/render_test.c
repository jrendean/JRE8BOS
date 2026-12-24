/* Offline full C render: independent integer synthesis of the original probe.
 * The staged generator uses Math.Sin; neither uses a native kernel as oracle. */
#include "../../src/apps/utils/app_mod.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char file[2364],output[APP_PCM_BLOCK*APP_PCM_CHANNELS];
static app_mod_song song;
static const signed char wave[32]={0,20,38,56,71,83,92,98,100,98,92,83,71,56,38,20,
    0,-20,-38,-56,-71,-83,-92,-98,-100,-98,-92,-83,-71,-56,-38,-20};
static const unsigned int periods[4]={428,339,285,214};
#ifdef MOD_RENDER_Z80_TEST
volatile unsigned int mod_render_test_failure;
volatile unsigned char mod_render_test_finished;
void mod_render_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_render_test_failure=__LINE__;mod_render_test_stop();}} while(0)
#endif
static unsigned char read_file(unsigned long at,unsigned char* out,unsigned int n) {
    if(at>sizeof file || n>sizeof file-at) return 0;
    memcpy(out,file+(unsigned int)at,n);return 1;
}
static unsigned char write_file(unsigned long at,const unsigned char* in,unsigned int n) {
    if(at>sizeof file || n>sizeof file-at) return 0;
    memcpy(file+(unsigned int)at,in,n);return 1;
}
static void fixture(void) {
    unsigned int i,at;unsigned char row,c;
    memset(file,0,sizeof file);memcpy(file+1080,"M.K.",4);
    file[950]=1;file[43]=128;file[45]=64;file[49]=128;
    for(row=0;row<=8;row+=8) for(c=0;c<4;++c) {
        at=1084+(unsigned int)row*16+(unsigned int)c*4;
        file[at]=(unsigned char)(periods[c]>>8);file[at+1]=(unsigned char)periods[c];file[at+2]=16;
    }
    file[1084+60*16+2]=15;
    for(i=0;i<256;++i) file[2108+i]=(unsigned char)wave[i&31];
}
static void render(unsigned char rate,unsigned long expected_bytes,unsigned long expected_hash) {
    unsigned int left;unsigned char n,i;unsigned long bytes=0,hash=2166136261UL;
    fixture();assert(app_mod_open(&song,sizeof file,rate,read_file));
    assert(app_mod_prepare(&song,read_file,write_file,0) && song.sample_shift==1);
    while((left=app_mod_tick(&song,read_file))!=0) while(left) {
        n=left>APP_PCM_BLOCK?APP_PCM_BLOCK:(unsigned char)left;
        assert(app_pcm_mix(song.voice,output,n,read_file));
        for(i=0;i<n;++i) {
            hash=(hash^output[i])*16777619UL;
#if APP_PCM_CHANNELS == 2
            hash=(hash^output[n+i])*16777619UL;
#endif
        }
        bytes+=(unsigned int)n*APP_PCM_CHANNELS;left-=n;
    }
    assert(song.ended && !song.error && bytes==expected_bytes);
    assert(hash==expected_hash);
#ifndef MOD_RENDER_Z80_TEST
    printf("C render rate=%u channels=%u bytes=%lu hash=%08lX\n",rate,APP_PCM_CHANNELS,bytes,hash);
#endif
}
static void run(void) {
#if APP_PCM_CHANNELS == 2
#ifdef MOD_RENDER_RATE
    render(MOD_RENDER_RATE,MOD_RENDER_BYTES,MOD_RENDER_HASH);
#else
    render(32,175780UL,0xD4169492UL);render(16,87890UL,0x83CF5B26UL);
#endif
#else
    render(24,65917UL,0xC958C5C9UL);render(12,32958UL,0xA9847260UL);
#endif
}
#ifdef MOD_RENDER_Z80_TEST
void system_main(void){run();mod_render_test_finished=1;mod_render_test_stop();}
#else
int main(void){run();puts("PASS: full portable C renders match independent PCM hashes");return 0;}
#endif
