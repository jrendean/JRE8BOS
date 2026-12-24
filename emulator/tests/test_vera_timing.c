#include "jre8emu/runner.h"
#include "jre8emu/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)
static void wr(emu_vera *v,uint8_t reg,uint8_t value)
{
    CHECK(emu_vera_access(v,reg,EMU_WRITE,&value)==EMU_OK);
    if(reg==0x1b || reg==0x1d) CHECK(emu_vera_advance(v,v->now+40)==EMU_OK);
}
static uint8_t rd(const emu_vera *v,uint8_t reg)
{ uint8_t value; CHECK(emu_vera_peek(v,reg,&value)==EMU_OK); return value; }
static void put(emu_vera *v,unsigned address,uint8_t value)
{
    wr(v,0,(uint8_t)address); wr(v,1,(uint8_t)(address>>8)); wr(v,2,(uint8_t)(address>>16)); wr(v,3,value);
    CHECK(emu_vera_advance(v,v->now+160)==EMU_OK);
}
static void test_raster(void)
{
    emu_vera *v=malloc(sizeof *v); unsigned i;
    CHECK(v); emu_vera_init(v);
    CHECK(rd(v,7)==8 && rd(v,8)==0 && rd(v,6)==0 && !emu_vera_irq(v));
    wr(v,6,2); CHECK(!emu_vera_irq(v));
    CHECK(emu_vera_advance(v,31999)==EMU_OK && rd(v,8)==0 && !(rd(v,7)&2));
    CHECK(emu_vera_advance(v,32000)==EMU_OK && rd(v,8)==1 && !(rd(v,7)&2));
    CHECK(emu_vera_advance(v,32039)==EMU_OK && !emu_vera_irq(v));
    CHECK(emu_vera_advance(v,32040)==EMU_OK && (rd(v,7)&2) && emu_vera_irq(v));
    wr(v,7,2); CHECK(!emu_vera_irq(v));
    wr(v,8,1); CHECK(rd(v,8)==1); /* Readback is scanline, not compare register. */
    CHECK(emu_vera_advance(v,64040)==EMU_OK && (rd(v,7)&2));
    wr(v,7,0xff); CHECK(rd(v,7)==8);
    CHECK(emu_vera_advance(v,15359999)==EMU_OK && !(rd(v,7)&1));
    CHECK(emu_vera_advance(v,15360000)==EMU_OK && (rd(v,7)&1) && v->frames==1);
    CHECK(!emu_vera_irq(v)); wr(v,6,1); CHECK(emu_vera_irq(v));
    wr(v,7,1); CHECK(!emu_vera_irq(v));
    CHECK(emu_vera_advance(v,32160000)==EMU_OK && v->frames==2 && emu_vera_irq(v));
    emu_vera_reset(v); CHECK(v->now==32160000 && v->frames==0 && rd(v,7)==8);
    CHECK(emu_vera_advance(v,47519999)==EMU_OK && !(rd(v,7)&1));
    CHECK(emu_vera_advance(v,47520000)==EMU_OK && (rd(v,7)&1));
    /* IEN bit 7 is comparator bit 8, bit 6 reads SCANLINE bit 8. */
    emu_vera_init(v); wr(v,6,0xff); CHECK(rd(v,6)==0x8f);
    CHECK(emu_vera_advance(v,8192000)==EMU_OK && rd(v,8)==0 && rd(v,6)==0xcf);
    CHECK(!(rd(v,7)&2));
    CHECK(emu_vera_advance(v,8224040)==EMU_OK && (rd(v,7)&2));
    /* Literal composer-counter vectors from rev4 RTL: one line lookahead
     * after the early next-frame reset, with the previous-line saturation. */
    CHECK(emu_vera_advance(v,16416000)==EMU_OK && rd(v,8)==255 && (rd(v,6)&64));
    CHECK(emu_vera_advance(v,16800000)==EMU_OK && rd(v,8)==1 && !(rd(v,6)&64));
    CHECK(emu_vera_advance(v,33184000)==EMU_OK && rd(v,8)==255 && (rd(v,6)&64));
    wr(v,6,8); wr(v,7,0xff); CHECK(emu_vera_irq(v) && (rd(v,7)&8));
    for(i=0;i<1024;++i) wr(v,0x1d,0);
    CHECK(!(rd(v,7)&8) && !emu_vera_irq(v));
    for(i=1024;i<4096;++i) wr(v,0x1d,0);
    CHECK(v->audio.count==4095 && (rd(v,0x1b)&128));
    wr(v,0x1b,128); CHECK(emu_vera_irq(v) && (rd(v,7)&8));
    wr(v,5,0x7e); CHECK(rd(v,5)==2 && rd(v,9)==0); wr(v,5,0); /* New-core version probe on rev4. */
    { uint8_t value=2; CHECK(emu_vera_access(v,9,EMU_WRITE,&value)==EMU_UNIMPLEMENTED); }
    emu_sd_close(&v->card); free(v);
}
static void test_prefetch(void)
{
    emu_vera *v=malloc(sizeof *v); uint8_t value; CHECK(v); emu_vera_init(v);
    v->vram[0x10]=0xa5; v->vram[0x11]=0xc3;
    wr(v,0,0x10);
    CHECK(rd(v,3)==0);
    CHECK(emu_vera_advance(v,80)==EMU_OK && rd(v,3)==0);
    CHECK(emu_vera_advance(v,120)==EMU_OK && rd(v,3)==0 && v->bus.latch==0xa5);
    CHECK(emu_vera_advance(v,160)==EMU_OK && rd(v,3)==0xa5);
    v->address_high[0]=0x10;
    CHECK(emu_vera_access(v,3,EMU_READ,&value)==EMU_OK && value==0xa5 && v->address[0]==0x11);
    CHECK(emu_vera_advance(v,320)==EMU_OK && rd(v,3)==0xc3);
    /* Writes through port 1 do not invalidate port 0's retained prefetch. */
    v->address[1]=0x11; value=0x3c;
    CHECK(emu_vera_access(v,4,EMU_WRITE,&value)==EMU_OK && v->vram[0x11]==0xc3);
    CHECK(emu_vera_advance(v,360)==EMU_OK && v->vram[0x11]==0xc3);
    CHECK(emu_vera_advance(v,400)==EMU_OK && v->vram[0x11]==0x3c && rd(v,4)==0);
    CHECK(emu_vera_advance(v,480)==EMU_OK && rd(v,4)==0x3c && rd(v,3)==0xc3);
    wr(v,0,0x11); CHECK(emu_vera_advance(v,640)==EMU_OK && rd(v,3)==0x3c);
    /* CPU reads retain the raw SPRAM shadow; display lookup masks its high byte. */
    v->address[1]=0x1fa01; value=0xff;
    CHECK(emu_vera_access(v,4,EMU_WRITE,&value)==EMU_OK);
    CHECK(emu_vera_advance(v,720)==EMU_OK && v->vram[0x1fa01]==255);
    CHECK(emu_vera_advance(v,800)==EMU_OK);
    /* DATA1 grants use the pending port, independently of CTRL.ADDRSEL. */
    v->address[1]=0x20; v->vram[0x20]=0x69;
    CHECK(emu_vera_access(v,4,EMU_READ,&value)==EMU_OK);
    CHECK(emu_vera_advance(v,920)==EMU_OK && v->scanout.engine.ram_data==0x69);
    CHECK(emu_vera_advance(v,960)==EMU_OK && rd(v,4)==0x69);
    v->address[1]=0x23; v->address_high[1]=0x10; value=0x99;
    CHECK(emu_vera_access(v,4,EMU_WRITE,&value)==EMU_OK && v->address[1]==0x24);
    CHECK(emu_vera_advance(v,1040)==EMU_OK && v->scanout.engine.ram_data==0x69 && v->vram[0x23]==0x99);
    CHECK(emu_vera_advance(v,1120)==EMU_OK && rd(v,4)==0);
    emu_sd_close(&v->card); free(v);
}
static void test_collisions(void)
{
    emu_vera *v=malloc(sizeof *v); uint16_t line[640];
    CHECK(v); emu_vera_init(v);
    put(v,0x1000,0x10); put(v,0x1020,0x20);
    put(v,0x1fc00,0x80); put(v,0x1fc06,0x14);
    put(v,0x1fc08,0x81); put(v,0x1fc0e,0x14);
    CHECK(emu_vera_sprite_line(v,0,line)==1 && (line[0]&255)==1);
    /* Higher depth wins despite later index, with collision mask retained. */
    put(v,0x1fc0e,0x1c); CHECK(emu_vera_sprite_line(v,0,line)==1 && (line[0]&255)==2);
    put(v,0x1fc0e,0x2c); CHECK(emu_vera_sprite_line(v,0,line)==0);
    put(v,0x1fc0e,0x1c);
    wr(v,6,4);
    CHECK(emu_vera_advance(v,15359999)==EMU_OK && !(rd(v,7)&0xf4));
    CHECK(emu_vera_advance(v,15360000)==EMU_OK && (rd(v,7)&0xf4)==0x10 && !emu_vera_irq(v));
    CHECK(emu_vera_advance(v,15360040)==EMU_OK && (rd(v,7)&0xf4)==0x14 && emu_vera_irq(v));
    wr(v,7,0xff); CHECK((rd(v,7)&0xf4)==0x10 && !emu_vera_irq(v));
    put(v,0x1fc0a,10); /* Stop overlapping before the next rendered frame. */
    CHECK(emu_vera_advance(v,32160000)==EMU_OK && !(rd(v,7)&0xf4) && !emu_vera_irq(v));
    put(v,0x1fc0a,0); put(v,0x1020,0); /* Transparent pixels cannot collide. */
    CHECK(emu_vera_sprite_line(v,0,line)==0);
    put(v,0x1020,0x20); put(v,0x1fc0e,0x10); /* Disabled depth cannot collide. */
    CHECK(emu_vera_sprite_line(v,0,line)==0);
    emu_sd_close(&v->card); free(v);
}
static void test_sprite_budget(void)
{
    emu_vera *v=malloc(sizeof *v); uint16_t line[640]; unsigned i;
    CHECK(v); emu_vera_init(v);
    for(i=0;i<64;++i) put(v,0x1000+i,1);
    for(i=0;i<10;++i) {
        unsigned at=0x1fc00+i*8;
        unsigned x=i<8?700:i==8?0:100;
        put(v,at,0x80); put(v,at+1,0x80);
        put(v,at+2,(uint8_t)x); put(v,at+3,(uint8_t)(x>>8));
        put(v,at+6,0x14); put(v,at+7,0x30);
    }
    /* Eight 99-clock sprites consume time even when clipped. The ninth
     * starts at clock 797, with its second pixel written on clock 798. */
    CHECK(emu_vera_sprite_line(v,0,line)==0);
    for(i=0;i<640;++i) CHECK((line[i]&255)==(i<2?1:0));
    emu_sd_close(&v->card); free(v);
}
static emu_result ack(void *context,emu_tick tick,uint8_t *value)
{ unsigned *count=context; (void)tick; ++*count; *value=0xff; return EMU_OK; }
static void test_cpu_irq(void)
{
    emu_machine *m=malloc(sizeof *m); emu_runner r; unsigned acks=0;
    const uint8_t c65[]={0xa9,1,0x8d,0x66,0xfe,0x58,0xcb,0x80,0xfd};
    const uint8_t h65[]={0xe6,0x40,0xa9,1,0x8d,0x67,0xfe,0x40};
    const uint8_t cz80[]={0x31,0,0x90,0xed,0x56,0x3e,1,0xd3,0x66,0xfb,0x76,0x18,0xfd};
    const uint8_t hz80[]={0x21,0,0x80,0x34,0x3e,1,0xd3,0x67,0xfb,0xed,0x4d};
    CHECK(m); emu_machine_init(m,emu_board_find("6502"));
    memcpy(m->rom,c65,sizeof c65); memcpy(m->rom+0x1000,h65,sizeof h65);
    m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80; m->rom[0x7ffe]=0; m->rom[0x7fff]=0x90;
    CHECK(!m->vera_irq_connected); CHECK(emu_runner_init(&r,m,1000000)==EMU_OK);
    CHECK(emu_runner_cycles(&r,17000)==EMU_OK && m->ram[0x40]==0 && emu_vera_irq(&m->vera));
    m->vera_irq_connected=true;
    CHECK(emu_runner_cycles(&r,100)==EMU_OK && m->ram[0x40]==1 && !emu_vera_irq(&m->vera));
    emu_runner_destroy(&r); emu_machine_destroy(m);
    emu_machine_init(m,emu_board_find("z80")); memcpy(m->rom,cz80,sizeof cz80); memcpy(m->rom+0x38,hz80,sizeof hz80);
    m->vera_irq_connected=true; CHECK(emu_runner_init(&r,m,1000000)==EMU_OK);
    r.int_ack=ack; r.int_ack_context=&acks;
    CHECK(emu_runner_cycles(&r,18000)==EMU_OK && m->ram[0x8000]==1 && acks==1 && !emu_vera_irq(&m->vera));
    emu_runner_destroy(&r); emu_machine_destroy(m); free(m);
}
int main(void)
{
    test_raster(); test_prefetch(); test_collisions(); test_sprite_budget(); test_cpu_irq();
    puts("PASS: VERA VGA scan/LINE/VSYNC, W1C/AFLOW/collision IRQs, sprite depth, disconnected default and 65C02/Z80 IRQ delivery");
    return 0;
}
