#include "jre8emu/host_input.h"
#include "jre8emu/snapshot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while(0)
static emu_gpio gpio;
static void advance(unsigned ns)
{
    emu_result result=emu_gpio_advance(&gpio,gpio.now+ns);
    if(result!=EMU_OK) fprintf(stderr,"Adapter fault %u PC=%04x time=%llu\n",result,gpio.adapter.avr.pc*2,(unsigned long long)gpio.now);
    CHECK(result==EMU_OK);
}
static void write_reg(unsigned reg,uint8_t value)
{ CHECK(emu_gpio_access(&gpio,(uint8_t)reg,EMU_WRITE,&value)==EMU_OK); }
static uint32_t message(void)
{
    uint32_t value=0; unsigned bit;
    write_reg(1,0x13); advance(37500);
    for(bit=0;bit<32;++bit) {
        value|=(uint32_t)(emu_gpio_peek(&gpio,2)&1)<<bit;
        write_reg(1,0x33); advance(37500); write_reg(1,0x13); advance(37500);
    }
    write_reg(1,3); advance(100000); return value;
}
static void expect(uint32_t wanted)
{
    uint32_t actual; advance(1000000); CHECK(emu_gpio_peek(&gpio,2)&2); actual=message();
    if(actual!=wanted) fprintf(stderr,"Runtime packet %08x, expected %08x\n",actual,wanted);
    CHECK(actual==wanted);
}
static void firmware(const char *path)
{
    emu_host_input in={0}; unsigned i;
    emu_gpio_init(&gpio); CHECK(emu_adapter_load(&gpio.adapter,path,0)==EMU_OK); in.firmware=true;
    write_reg(3,0x81); write_reg(1,3); advance(300000000);
    CHECK(gpio.adapter.ps2[0].stream && gpio.adapter.ps2[1].stream);
    for(i=0;i<100;++i) {
        unsigned quiet=0;
        while(quiet<20) {
            advance(1000000);
            if(emu_gpio_peek(&gpio,2)&2) { CHECK((message()&255)==0x7f); break; }
            ++quiet;
        }
        if(quiet==20) break;
    }
    CHECK(i<100);
    CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK); emu_host_input_drain(&in,&gpio); advance(5000000);
    expect(0x001c0010); expect(0x00610012);
    CHECK(emu_host_key(&in,0x1c,false,false)==EMU_OK); emu_host_input_drain(&in,&gpio); advance(5000000);
    expect(0x001c0011);
    CHECK(emu_host_snes(&in,0,0x841)==EMU_OK); emu_host_input_drain(&in,&gpio); advance(100000000);
    expect(0x08410120);
    CHECK(emu_host_snes(&in,0,0)==EMU_OK); emu_host_input_drain(&in,&gpio); advance(100000000);
    expect(0x00000120);
    CHECK(emu_host_mouse(&in,3,-2,1)==EMU_OK); emu_host_input_drain(&in,&gpio); advance(20000000);
    expect(0x00010531); expect(0xfe030530);
    if(gpio.adapter.ps2[1].id==3) {
        CHECK(emu_host_wheel(&in,-1)==EMU_OK); emu_host_input_drain(&in,&gpio); advance(10000000); expect(0x00ff0532);
    }
    CHECK(emu_host_key(&in,0x12,false,true)==EMU_OK && emu_host_key(&in,0x32,false,true)==EMU_OK);
    emu_host_input_drain(&in,&gpio); advance(5000000); expect(0x00320010); expect(0x00420012);
    emu_host_release(&in); emu_host_input_drain(&in,&gpio); advance(10000000);
    { /* Independent keyboard and mouse links may complete in either order. */
        unsigned seen=0;
        for(i=0;i<2;++i) {
            uint32_t event; advance(1000000); CHECK(emu_gpio_peek(&gpio,2)&2); event=message();
            if(event==0x00320011) seen|=1; else if(event==0x00000531) seen|=2; else CHECK(0);
        }
        CHECK(seen==3);
    }
    CHECK(!in.count && !in.held[0x32] && !in.transmitted[0x32]);
    puts("PASS: scheduled AVR firmware, automatic PS/2 negotiation, keyboard/modifiers/release, mouse/wheel and SNES over PPI");
}
static void synthetic(void)
{
    const uint8_t code[]={0x0c,0xe0,0x07,0xbb,0x08,0xe0,0x08,0xbb,0xff,0xcf};
    FILE *file=fopen("adapter-test.bin","wbx"); CHECK(file);
    CHECK(fwrite(code,1,sizeof code,file)==sizeof code && !fclose(file));
    emu_gpio_init(&gpio); CHECK(emu_adapter_load(&gpio.adapter,"adapter-test.bin",0)==EMU_OK);
    write_reg(3,0x81); write_reg(1,3); advance(10000);
    CHECK((emu_gpio_peek(&gpio,2)&3)==2 && gpio.adapter.avr.cycle>=80);
    CHECK(emu_gpio_queue_input(&gpio,0x1234)==EMU_UNIMPLEMENTED);
    CHECK(emu_adapter_advance(&gpio.adapter,UINT64_MAX)==EMU_OVERFLOW && gpio.adapter.now==10000);
    {
        emu_host_input in={0}; in.firmware=true;
        in.transmitted[0x1c]=true; /* The host already queued a break, then lost focus. */
        CHECK(emu_host_key(&in,0x1c,false,false)==EMU_OK); emu_host_release(&in);
        CHECK(in.count==6 && (in.packets[0]&255)==0x80 && !(in.packets[0]>>24));
        CHECK(in.packets[1]==0x00000531);
        for(unsigned i=0;i<4;++i) CHECK(in.packets[i+2]==(0x20|((i+1)<<8)));
    }
    for(unsigned cpu=0;cpu<2;++cpu) {
        emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input in={0}; uint8_t expected[32],actual[32];
        CHECK(m); emu_machine_init(m,emu_board_find(cpu?"z80":"6502"));
        m->rom[1]=0; m->rom[2]=cpu?0:0x80;
        if(cpu) m->rom[0]=0xc3;
        else { m->rom[0]=0x4c; m->rom[2]=0x80; m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80; }
        CHECK(emu_adapter_load(&m->gpio.adapter,"adapter-test.bin",0)==EMU_OK); in.firmware=true;
        CHECK(emu_runner_init(&r,m,10000000)==EMU_OK && emu_runner_cycles(&r,31)==EMU_OK);
        CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK); emu_host_input_drain(&in,&m->gpio);
        CHECK(emu_snapshot_save(&r,&in,"adapter.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,137)==EMU_OK && emu_snapshot_digest(&r,&in,expected)==EMU_OK);
        CHECK(emu_snapshot_load(&r,&in,"adapter.state")==EMU_OK);
        CHECK(m->gpio.adapter.avr.context==&m->gpio.adapter && in.transmitted[0x1c]);
        CHECK(emu_runner_cycles(&r,137)==EMU_OK && emu_snapshot_digest(&r,&in,actual)==EMU_OK);
        CHECK(!memcmp(expected,actual,32));
        m->gpio.adapter.avr.flash[3]^=1;
        CHECK(emu_snapshot_load(&r,&in,"adapter.state")==EMU_INVALID); m->gpio.adapter.avr.flash[3]^=1;
        emu_runner_destroy(&r); emu_machine_destroy(m); free(m); CHECK(!remove("adapter.state"));
    }
    CHECK(!remove("adapter-test.bin")); puts("PASS: AVR/PPI scheduling, queued wire bytes, snapshot continuation and firmware identity");
}
static void firmware_snapshots(const char *path)
{
    for(unsigned cpu=0;cpu<2;++cpu) {
        emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input in={0}; uint8_t expected[32],actual[32];
        CHECK(m); emu_machine_init(m,emu_board_find(cpu?"z80":"6502"));
        m->rom[0]=cpu?0xc3:0x4c; m->rom[1]=0; m->rom[2]=cpu?0:0x80;
        if(!cpu) { m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80; }
        CHECK(emu_adapter_load(&m->gpio.adapter,path,0)==EMU_OK); in.firmware=true;
        CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
        CHECK(emu_host_key(&in,0x1c,false,true)==EMU_OK); emu_host_input_drain(&in,&m->gpio);
        for(unsigned i=0;i<8;++i) {
            CHECK(emu_runner_cycles(&r,1397+i*123)==EMU_OK);
            CHECK(emu_snapshot_save(&r,&in,"adapter-live.state")==EMU_OK);
            CHECK(emu_runner_cycles(&r,6143)==EMU_OK && emu_snapshot_digest(&r,&in,expected)==EMU_OK);
            CHECK(emu_snapshot_load(&r,&in,"adapter-live.state")==EMU_OK);
            CHECK(emu_runner_cycles(&r,6143)==EMU_OK && emu_snapshot_digest(&r,&in,actual)==EMU_OK);
            CHECK(!memcmp(expected,actual,32));
        }
        emu_runner_destroy(&r); emu_machine_destroy(m); free(m); CHECK(!remove("adapter-live.state"));
    }
    puts("PASS: both host CPUs restore actual AVR firmware during live PS/2 startup and pending input");
}
int main(int argc,char **argv)
{
    if(argc==2) { firmware(argv[1]); firmware_snapshots(argv[1]); }
    else if(argc==1) synthetic(); else return 2; return 0;
}
