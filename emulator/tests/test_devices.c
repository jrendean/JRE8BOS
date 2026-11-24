#include "jre8emu/machine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)

static void vera_write(emu_vera *v,uint8_t reg,uint8_t data)
{ CHECK(emu_vera_access(v,reg,EMU_WRITE,&data)==EMU_OK); }
static uint8_t vera_read(emu_vera *v,uint8_t reg)
{ uint8_t data=0; CHECK(emu_vera_access(v,reg,EMU_READ,&data)==EMU_OK); return data; }
static void test_vera(void)
{
    emu_vera *v=malloc(sizeof *v); uint8_t data;
    CHECK(v!=NULL); emu_vera_init(v);
    vera_write(v,0,0xff); vera_write(v,1,0xff); vera_write(v,2,0x11);
    vera_write(v,3,0xa5); CHECK(v->vram[0x1ffff]==0xa5 && v->address[0]==0);
    vera_write(v,5,1); vera_write(v,0,0x10); vera_write(v,2,0x10);
    vera_write(v,4,0x55); CHECK(v->vram[0x10]==0x55 && v->address[1]==0x11);
    vera_write(v,0,0x10); CHECK(emu_vera_peek(v,4,&data)==EMU_OK && data==0x55 && v->address[1]==0x10);
    CHECK(vera_read(v,4)==0x55 && v->address[1]==0x11);
    vera_write(v,5,0); vera_write(v,0,1); vera_write(v,1,0xfa); vera_write(v,2,1);
    vera_write(v,3,0xff); CHECK(v->vram[0x1fa01]==15);
    vera_write(v,0x1f,1); vera_write(v,0x1e,0xaa);
    CHECK(vera_read(v,0x1f)&0x80);
    CHECK(emu_vera_advance(v,799)==EMU_OK && v->spi_busy);
    CHECK(emu_vera_advance(v,800)==EMU_OK && !v->spi_busy && vera_read(v,0x1e)==0xff);
    vera_write(v,0x1f,7);
    CHECK(emu_vera_peek(v,0x1e,&data)==EMU_OK && !v->spi_busy);
    CHECK(vera_read(v,0x1e)==0xff && v->spi_busy && v->spi_deadline==26400);
    CHECK(emu_vera_advance(v,26400)==EMU_OK);
    CHECK(emu_vera_advance(v,1)==EMU_BAD_TIME);
    data=1; CHECK(emu_vera_access(v,6,EMU_WRITE,&data)==EMU_OK && !emu_vera_irq(v));
    emu_sd_close(&v->card); free(v);
}
static uint8_t transfer(emu_sd *s,uint8_t value,emu_tick *tick)
{ *tick+=1000; return emu_sd_transfer(s,value,*tick); }
static uint8_t command(emu_sd *s,uint8_t cmd,uint32_t arg,uint8_t crc,emu_tick *tick)
{
    unsigned i; uint8_t result=0xff;
    transfer(s,(uint8_t)(0x40|cmd),tick);
    for(i=0;i<4;++i) transfer(s,(uint8_t)(arg>>(24-i*8)),tick);
    transfer(s,crc,tick);
    for(i=0;i<16 && result==0xff;++i) result=transfer(s,0xff,tick);
    return result;
}
static void test_sd(void)
{
    const char *path="jre8emu-sd-fixture.img";
    emu_sd s; emu_tick tick=0; uint8_t bytes[1024],check[512]; unsigned i;
    FILE *file=fopen(path,"wbx"); CHECK(file!=NULL);
    for(i=0;i<sizeof bytes;++i) bytes[i]=(uint8_t)i;
    CHECK(fwrite(bytes,1,sizeof bytes,file)==sizeof bytes && fclose(file)==0);
    emu_sd_init(&s); CHECK(emu_sd_open(&s,path)==EMU_OK);
    for(i=0;i<10;++i) CHECK(transfer(&s,0xff,&tick)==0xff);
    emu_sd_select(&s,true);
    CHECK(command(&s,0,0,1,&tick)==9); /* Invalid mandatory command CRC. */
    CHECK(command(&s,0,0,0x95,&tick)==1);
    CHECK(command(&s,8,0x1aa,0x87,&tick)==1);
    CHECK(transfer(&s,0xff,&tick)==0 && transfer(&s,0xff,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==1 && transfer(&s,0xff,&tick)==0xaa);
    CHECK(command(&s,55,0,1,&tick)==1);
    emu_sd_select(&s,false); emu_sd_select(&s,true);
    CHECK(command(&s,41,0x40000000,1,&tick)==0);
    CHECK(command(&s,58,0,1,&tick)==0 && transfer(&s,0xff,&tick)==0xc0);
    for(i=0;i<3;++i) transfer(&s,0xff,&tick);
    CHECK(command(&s,17,1,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    for(i=0;i<512;++i) CHECK(transfer(&s,0xff,&tick)==(uint8_t)i);
    transfer(&s,0xff,&tick); transfer(&s,0xff,&tick);
    CHECK(command(&s,24,1,1,&tick)==0);
    transfer(&s,0xfe,&tick);
    for(i=0;i<512;++i) transfer(&s,0x5a,&tick);
    transfer(&s,0xff,&tick); transfer(&s,0xff,&tick);
    CHECK(transfer(&s,0xff,&tick)==5 && transfer(&s,0xff,&tick)==0);
    tick+=1000000;
    CHECK(transfer(&s,0xff,&tick)==0xff);
    CHECK(emu_sd_sector_read(&s,1,check)==EMU_OK);
    for(i=0;i<512;++i) CHECK(check[i]==0x5a);
    CHECK(command(&s,17,2,1,&tick)==0x20);
    CHECK(command(&s,63,0,1,&tick)==4);
    emu_sd_close(&s);
    file=fopen(path,"rb"); CHECK(file!=NULL);
    CHECK(fread(bytes,1,sizeof bytes,file)==sizeof bytes && fclose(file)==0);
    for(i=0;i<sizeof bytes;++i) CHECK(bytes[i]==(uint8_t)i);
    CHECK(remove(path)==0);
}

static void line(emu_rtc *r,bool scl,bool sda) { emu_rtc_lines(r,scl,sda); }
static void start(emu_rtc *r) { line(r,true,true); line(r,true,false); line(r,false,false); }
static void stop(emu_rtc *r) { line(r,false,false); line(r,true,false); line(r,true,true); }
static bool send(emu_rtc *r,uint8_t byte)
{
    unsigned b; bool ack;
    for(b=0;b<8;++b) { bool bit=(byte&(0x80u>>b))!=0; line(r,false,bit); line(r,true,bit); line(r,false,bit); }
    line(r,false,true); line(r,true,true); ack=!r->sda; line(r,false,true); return ack;
}
static uint8_t get(emu_rtc *r,bool ack)
{
    unsigned b; uint8_t byte=0;
    for(b=0;b<8;++b) { line(r,true,true); byte=(uint8_t)((byte<<1)|(r->sda?1:0)); line(r,false,true); }
    line(r,false,!ack); line(r,true,!ack); line(r,false,!ack); line(r,false,true); return byte;
}
static void test_rtc(void)
{
    emu_rtc r;
    emu_rtc_init(&r);
    start(&r); CHECK(send(&r,0xde) && send(&r,0x20) && send(&r,0xa5)); stop(&r);
    start(&r); CHECK(send(&r,0xde) && send(&r,0x20));
    start(&r); CHECK(send(&r,0xdf)); CHECK(get(&r,false)==0xa5); stop(&r);
    start(&r); CHECK(!send(&r,0xd0)); stop(&r);
    start(&r); CHECK(send(&r,0xde) && !send(&r,0x60)); stop(&r);
    r.regs[0]=0xd9; r.regs[1]=0x59; r.regs[2]=0x23; r.regs[4]=0x28; r.regs[5]=0x22;
    emu_rtc_advance(&r,1000000000);
    CHECK(r.regs[0]==0x80 && r.regs[1]==0 && r.regs[2]==0 && r.regs[4]==0x29);
    r.regs[0]=0; emu_rtc_advance(&r,3000000000); CHECK(r.regs[0]==0);
    CHECK(r.regs[0x20]==0xa5); emu_rtc_bus_reset(&r); CHECK(r.regs[0x20]==0xa5);
}
static void gpio_write(emu_gpio *g,uint8_t reg,uint8_t data)
{ CHECK(emu_gpio_access(g,reg,EMU_WRITE,&data)==EMU_OK); }
static void test_gpio(void)
{
    emu_gpio g; unsigned i; uint32_t packet=0;
    emu_gpio_init(&g); gpio_write(&g,3,0x81); gpio_write(&g,1,3);
    CHECK((emu_gpio_peek(&g,2)&15)==12); /* Open-drain released bus, empty adapter. */
    CHECK(emu_gpio_queue_input(&g,0x00080120)==EMU_OK);
    CHECK(emu_gpio_peek(&g,2)&2);
    gpio_write(&g,1,0x13);
    for(i=0;i<32;++i) {
        packet|=(uint32_t)(emu_gpio_peek(&g,2)&1)<<i;
        gpio_write(&g,1,0x33); gpio_write(&g,1,0x13);
    }
    gpio_write(&g,1,3); CHECK(packet==0x00080120 && !g.active);
    CHECK(!(emu_gpio_peek(&g,2)&3));
    for(i=0;i<15;++i) CHECK(emu_gpio_queue_input(&g,i)==EMU_OK);
    CHECK(emu_gpio_queue_input(&g,16)==EMU_OVERFLOW);
    gpio_write(&g,3,0x0f); CHECK(g.ppi[0].latch[2]&0x80); /* BSR. */
    { uint8_t mode=0xa0; CHECK(emu_gpio_access(&g,3,EMU_WRITE,&mode)==EMU_UNIMPLEMENTED); }
}
int main(void)
{
    test_vera(); test_sd(); test_rtc(); test_gpio();
    puts("PASS: VERA ports/SPI deadlines, SD protocol/CRC/overlay, RTC I2C/rollover, 8255/adapter transport");
    return 0;
}
