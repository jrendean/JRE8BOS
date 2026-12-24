#include "jre8emu/vera.h"
#include "jre8emu/snapshot.h"
#include "../../src/apps/diag/app_vera_probe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x);exit(1); } } while(0)
static emu_vera *v;
static emu_runner *runner;
static void advance(void) {
    if(runner) CHECK(emu_runner_cycles(runner,4)==EMU_OK);
    else CHECK(emu_vera_advance(v,v->now+400)==EMU_OK);
}
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    uint8_t value;advance();CHECK(emu_vera_access(v,reg,EMU_READ,&value)==EMU_OK);return value;
}
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    advance();CHECK(emu_vera_access(v,reg,EMU_WRITE,&value)==EMU_OK);
}
static void wr(unsigned reg,unsigned value) { app_platform_vera_write_reg((uint8_t)reg,(uint8_t)value); }
static void address(unsigned port,uint32_t at,uint8_t flags) {
    wr(5,port);wr(0,at&255);wr(1,(at>>8)&255);wr(2,((at>>16)&1)|flags);
}
static void fx(unsigned page,unsigned reg,unsigned value) { wr(5,page*2);wr(reg,value);wr(5,0); }
static void settled(void) { advance(); }
static void physical_observation(const char *path,uint8_t profile) {
    app_vera_probe sample;CHECK(emu_vera_set_profile(v,profile)==EMU_OK);
    v->composer[0][0]=0x51;v->composer[0][2]=64;v->scanout.field=true;
    CHECK(app_vera_probe_capture(&sample)==1 && sample.increments);
    CHECK(sample.ctrl_after==sample.ctrl_before && sample.spi_after==sample.spi_before &&
        !memcmp(sample.addr_after,sample.addr_before,sizeof sample.addr_before));
    FILE *file=fopen(path,"r");CHECK(file);char line[256];unsigned checked=0;
    while(fgets(line,sizeof line,file)) {
        unsigned x[6];
        if(!strncmp(line,"BANK ",5)) {
            CHECK(sscanf(line+5,"%x %x %x %x %x %x",x,x+1,x+2,x+3,x+4,x+5)==6 && x[0]<64);
            CHECK(sample.bank_ctrl[x[0]]==x[1]);
            for(unsigned i=0;i<4;++i) CHECK(sample.bank_data[x[0]][i]==x[i+2]);++checked;
        } else if(!strncmp(line,"HIGH ",5)) {
            CHECK(sscanf(line+5,"%x %x %x",x,x+1,x+2)==3 && x[0]<2);
            unsigned i;for(i=0;i<9 && app_vera_probe_high_values[i]!=x[1];++i) { }
            CHECK(i<9 && sample.high[x[0]][i]==x[2]);++checked;
        } else if(!strncmp(line,"INC ",4)) {
            CHECK(sscanf(line+4,"%x %x %x %x %x %x",x,x+1,x+2,x+3,x+4,x+5)==6 && x[0]<2 && x[1]<2 && x[2]<16);
            for(unsigned i=0;i<3;++i) CHECK(sample.increment[x[0]][x[1]][x[2]][i]==x[i+3]);++checked;
        } else if(!strncmp(line,"SPI ",4)) {
            CHECK(sscanf(line+4,"%x %x",x,x+1)==2);
            unsigned i;for(i=0;i<8 && app_vera_probe_spi_values[i]!=x[0];++i) { }
            CHECK(i<8 && sample.spi[i]==x[1]);++checked;
        }
    }
    CHECK(!ferror(file) && !fclose(file) && checked==154);
    printf("PASS: all 154 controlled installed-module observation rows match %s\n",emu_vera_profile_name(profile));
}
static void runtime_bus(void) {
    CHECK(emu_vera_set_profile(v,EMU_VERA_R48)==EMU_OK);
    v->vram[0x200]=0xaa;v->vram[0x201]=0xcc;
    address(1,0x200,0);settled();address(0,0x200,16);settled();
    uint8_t value=0x5a;CHECK(emu_vera_access(v,3,EMU_WRITE,&value)==EMU_OK && v->vram[0x200]==0xaa);
    CHECK(emu_vera_advance(v,v->now+40)==EMU_OK && v->vram[0x200]==0xaa);
    CHECK(emu_vera_advance(v,v->now+40)==EMU_OK && v->vram[0x200]==0x5a);
    CHECK(emu_vera_advance(v,v->now+80)==EMU_OK && v->fx.data[0]==0xcc && v->fx.data[1]==0xaa);
    address(0,0x1fa01,0);wr(3,255);settled();
    CHECK(v->vram[0x1fa01]==255 && v->palette[1]==15 && v->fx.data[0]==255);
    address(0,0x1fc06,0);wr(3,0x9c);settled();CHECK(v->sprite_attrs[6]==0x9c && v->vram[0x1fc06]==0x9c);
    for(unsigned i=0;i<4;++i) fx(6,9+i,0x12+i*0x22);
    fx(2,9,64);memset(v->vram+0x1000,0xee,4);address(0,0x1001,0);wr(3,0x55);settled();
    for(unsigned i=0;i<4;++i) CHECK(v->vram[0x1000+i]==0x1e + i*0x20);
    const uint8_t transparent[]={0,32,0,4};
    for(unsigned i=0;i<4;++i) fx(6,9+i,transparent[i]);
    fx(2,9,192);memset(v->vram+0x1000,0xee,4);wr(3,255);settled();
    CHECK(v->vram[0x1000]==0xee && v->vram[0x1001]==32 && v->vram[0x1002]==0xee && v->vram[0x1003]==4);
    fx(2,9,4);v->vram[0x1100]=0x3c;address(0,0x1100,4);wr(3,0xab);settled();CHECK(v->vram[0x1100]==0xac);
    wr(3,0xb7);settled();CHECK(v->vram[0x1100]==0xa7 && v->fx.address[0]==0x1101 && !(v->fx.flags[0]&2));
    fx(6,9,2);fx(6,10,0);fx(6,11,3);fx(6,12,0);fx(2,12,0x90);settled();CHECK(emu_fx_output(&v->fx)==6);
    wr(5,12);(void)app_platform_vera_read_reg(10);settled();CHECK(v->fx.accumulator==6 && emu_fx_output(&v->fx)==12);
    CHECK(emu_vera_peek(v,9,&value)==EMU_OK);settled();CHECK(v->fx.accumulator==6);
    (void)app_platform_vera_read_reg(9);settled();CHECK(!v->fx.accumulator && emu_fx_output(&v->fx)==6);
    puts("PASS: clocked writes/prefetch, per-port cache, dedicated RAM views, cache masks/transparency, nibbles and MAC peek/access semantics");
}
static void continuations(const char *name,uint8_t profile) {
    emu_machine *m=malloc(sizeof *m);CHECK(m);emu_machine_init(m,emu_board_find(name));
    v=&m->vera;CHECK(emu_vera_set_profile(v,profile)==EMU_OK);
    m->rom[0]=m->board->id==EMU_Z80?0xc3:0x4c;m->rom[1]=0;m->rom[2]=m->board->id==EMU_Z80?0:0x80;
    m->rom[0x7ffc]=0;m->rom[0x7ffd]=0x80;
    emu_runner r;emu_host_input input={0};CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);runner=&r;
    v->composer[0][0]=0x71;v->regs[13]=v->regs[20]=7;v->regs[15]=0x20;v->regs[22]=0x40;
    memset(v->vram+0x4000,1,0x4000);memset(v->vram+0x8000,2,0x4000);
    for(unsigned i=0;i<64;++i) { address(0,0x1f9c0+i,0);wr(3,i%4==2?255:i%4==3?31:255); }
    uint8_t expected[32],actual[32];
    const uint8_t modes[]={0,4,64,192,1,6,7};
    for(unsigned i=0;i<64;++i) {
        fx(6,9,i);fx(6,10,i+1);fx(2,9,modes[i%7]);fx(3,9,i*7);fx(3,10,i&127);
        address(i&1,0x1fff0+i,(uint8_t)((i%16)<<4));
        uint8_t data=(uint8_t)(i*37);CHECK(emu_vera_access(v,(uint8_t)(3+(i&1)),EMU_WRITE,&data)==EMU_OK);
        emu_audio_control(&v->audio,0x3f);v->audio.rate=128;emu_audio_write(&v->audio,(uint8_t)i);
        CHECK(emu_snapshot_save(&r,&input,"r48-active.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,73)==EMU_OK && emu_snapshot_digest(&r,&input,expected)==EMU_OK);
        CHECK(emu_snapshot_load(&r,&input,"r48-active.state")==EMU_OK && v->profile==profile && v->audio.r48);
        CHECK(emu_runner_cycles(&r,73)==EMU_OK && emu_snapshot_digest(&r,&input,actual)==EMU_OK && !memcmp(expected,actual,32));
        CHECK(emu_snapshot_load(&r,&input,"r48-active.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,1)==EMU_OK);
    }
    CHECK(!remove("r48-active.state"));runner=NULL;emu_runner_destroy(&r);emu_machine_destroy(m);free(m);
    printf("PASS: %s %s 64 complete-machine active FX/graphics/audio snapshot continuations\n",name,emu_vera_profile_name(profile));
}
int main(int argc,char **argv) {
    CHECK(argc==3);v=malloc(sizeof *v);CHECK(v);emu_vera_init(v);
    physical_observation(argv[1],EMU_VERA_R48);physical_observation(argv[2],EMU_VERA_R48_Z80);runtime_bus();free(v);
    continuations("6502",EMU_VERA_R48);continuations("z80",EMU_VERA_R48);continuations("z80",EMU_VERA_R48_Z80);return 0;
}
