#include "jre8emu/machine.h"
#include "jre8emu/hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)

static void vera_write(emu_vera *v,uint8_t reg,uint8_t data)
{
    CHECK(emu_vera_access(v,reg,EMU_WRITE,&data)==EMU_OK);
    if(reg<=4) CHECK(emu_vera_advance(v,v->now+160)==EMU_OK);
}
static uint8_t vera_read(emu_vera *v,uint8_t reg)
{ uint8_t data=0; CHECK(emu_vera_access(v,reg,EMU_READ,&data)==EMU_OK); return data; }
static void test_vera(void)
{
    emu_vera *v=malloc(sizeof *v); uint8_t data;
    CHECK(v!=NULL); emu_vera_init(v);
    vera_write(v,0x1d,0xa5);
    CHECK(emu_vera_advance(v,40)==EMU_OK);
    CHECK(v->audio.count==1 && vera_read(v,0x1d)==0 && v->audio.count==1);
    CHECK(emu_vera_peek(v,0x1d,&data)==EMU_OK && data==0 && v->audio.count==1);
    vera_write(v,0x11,0xff); vera_write(v,0x13,0xff);
    vera_write(v,0x18,0xff); vera_write(v,0x1a,0xff);
    CHECK(vera_read(v,0x11)==15 && vera_read(v,0x13)==15);
    CHECK(vera_read(v,0x18)==15 && vera_read(v,0x1a)==15);
    vera_write(v,0,0xff); vera_write(v,1,0xff); vera_write(v,2,0x11);
    vera_write(v,3,0xa5); CHECK(v->vram[0x1ffff]==0xa5 && v->address[0]==0);
    vera_write(v,5,1); vera_write(v,0,0x10); vera_write(v,2,0x10);
    vera_write(v,4,0x55); CHECK(v->vram[0x10]==0x55 && v->address[1]==0x11);
    vera_write(v,0,0x10); CHECK(emu_vera_peek(v,4,&data)==EMU_OK && data==0x55 && v->address[1]==0x10);
    CHECK(vera_read(v,4)==0x55 && v->address[1]==0x11);
    vera_write(v,5,0); vera_write(v,0,1); vera_write(v,1,0xfa); vera_write(v,2,1);
    /* CPU reads see raw SPRAM; the palette display port masks its high byte. */
    vera_write(v,3,0xff); CHECK(v->vram[0x1fa01]==255);
    vera_write(v,0x1f,1); vera_write(v,0x1e,0xaa);
    CHECK(vera_read(v,0x1f)&0x80);
    emu_tick deadline=v->spi_deadline;
    CHECK(emu_vera_advance(v,deadline-1)==EMU_OK && v->spi_busy);
    CHECK(emu_vera_advance(v,deadline)==EMU_OK && !v->spi_busy && vera_read(v,0x1e)==0xff);
    vera_write(v,0x1f,7);
    CHECK(emu_vera_peek(v,0x1e,&data)==EMU_OK && !v->spi_busy);
    CHECK(vera_read(v,0x1e)==0xff && v->spi_busy && v->spi_deadline==deadline+25600);
    CHECK(emu_vera_advance(v,v->spi_deadline)==EMU_OK);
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
    CHECK(command(&s,58,0,1,&tick)==1 && transfer(&s,0xff,&tick)==0);
    for(i=0;i<3;++i) transfer(&s,0xff,&tick);
    CHECK(command(&s,9,0,1,&tick)==1 && transfer(&s,0xff,&tick)==0xff);
    CHECK(command(&s,55,0,1,&tick)==1);
    CHECK(command(&s,51,0,1,&tick)==1 && transfer(&s,0xff,&tick)==0xff);
    CHECK(command(&s,8,0x1aa,0x87,&tick)==1);
    CHECK(transfer(&s,0xff,&tick)==0 && transfer(&s,0xff,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==1 && transfer(&s,0xff,&tick)==0xaa);
    CHECK(command(&s,8,0x1b7,0x7f,&tick)==1);
    CHECK(transfer(&s,0xff,&tick)==0 && transfer(&s,0xff,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==1 && transfer(&s,0xff,&tick)==0xb7);
    CHECK(command(&s,8,0x2b7,0x45,&tick)==1);
    CHECK(transfer(&s,0xff,&tick)==0 && transfer(&s,0xff,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0 && transfer(&s,0xff,&tick)==0xb7);
    CHECK(command(&s,55,0,1,&tick)==1);
    emu_sd_select(&s,false); emu_sd_select(&s,true);
    CHECK(command(&s,41,0x40000000,1,&tick)==0);
    CHECK(command(&s,58,0,1,&tick)==0 && transfer(&s,0xff,&tick)==0xc0);
    for(i=0;i<3;++i) transfer(&s,0xff,&tick);
    CHECK(command(&s,51,0,1,&tick)==4);
    CHECK(command(&s,55,0,1,&tick)==0);
    CHECK(command(&s,51,0,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    CHECK(transfer(&s,0xff,&tick)==2 && transfer(&s,0xff,&tick)==1);
    for(i=0;i<6;++i) CHECK(transfer(&s,0xff,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0x37 && transfer(&s,0xff,&tick)==0xc7);
    CHECK(command(&s,51,0,1,&tick)==4); /* CMD55 applies once. */
    CHECK(command(&s,55,0,1,&tick)==0 && command(&s,13,0,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0); /* R2 second byte precedes SD Status. */
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    for(i=0;i<66;++i) CHECK(transfer(&s,0xff,&tick)==0); /* 64 status bytes plus CRC. */
    CHECK(command(&s,13,0,1,&tick)==0 && transfer(&s,0xff,&tick)==0);
    for(i=0;i<2;++i) {
        unsigned byte;
        uint32_t arg=i?UINT32_C(0x80fffff1):UINT32_C(0x00fffff0);
        CHECK(command(&s,6,arg,1,&tick)==0);
        CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
        for(byte=0;byte<64;++byte) {
            uint8_t expected=0;
            if(byte==1 && !i) expected=100;
            if(byte>=2 && byte<=13) expected=(uint8_t)((byte&1)?1:0x80);
            if(byte==16 && i) expected=15; /* Unsupported high-speed selection. */
            CHECK(transfer(&s,0xff,&tick)==expected);
        }
        CHECK(transfer(&s,0xff,&tick)==(i?0x73:0x4f));
        CHECK(transfer(&s,0xff,&tick)==(i?0xa4:0x18));
    }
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
    /* Command CRCs are independent polynomial-division fixtures; the all-zero
     * payload has CRC16 zero. Rejected writes must retain the previous sector. */
    CHECK(command(&s,59,1,1,&tick)==0 && s.crc_enabled);
    CHECK(command(&s,24,1,1,&tick)==8);
    CHECK(command(&s,24,1,0x7d,&tick)==0); transfer(&s,0xfe,&tick);
    for(i=0;i<513;++i) transfer(&s,0,&tick);
    transfer(&s,1,&tick); CHECK(transfer(&s,0xff,&tick)==0x0b);
    tick+=1000000; CHECK(emu_sd_sector_read(&s,1,check)==EMU_OK && check[0]==0x5a);
    CHECK(command(&s,24,1,0x7d,&tick)==0); transfer(&s,0xfe,&tick);
    for(i=0;i<514;++i) transfer(&s,0,&tick);
    CHECK(transfer(&s,0xff,&tick)==5); tick+=1000000;
    CHECK(command(&s,17,1,0x47,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    for(i=0;i<514;++i) CHECK(transfer(&s,0xff,&tick)==0);
    /* A good first block advances the address. A bad second block enters
     * neither programming busy nor a third data phase, and CMD12 works. */
    CHECK(command(&s,25,0,0x03,&tick)==0);
    CHECK(s.written_blocks==0);
    transfer(&s,0xfc,&tick);
    for(i=0;i<514;++i) transfer(&s,0,&tick);
    CHECK(transfer(&s,0xff,&tick)==5 && transfer(&s,0xff,&tick)==0);
    CHECK(s.written_blocks==1);
    tick+=250000;
    transfer(&s,0xfc,&tick);
    for(i=0;i<512;++i) transfer(&s,0x88,&tick);
    transfer(&s,0,&tick); transfer(&s,0,&tick);
    CHECK(transfer(&s,0xff,&tick)==0x0b && transfer(&s,0xff,&tick)==0xff);
    CHECK(command(&s,12,0,0x61,&tick)==0);
    CHECK(command(&s,55,0,0x65,&tick)==0);
    CHECK(command(&s,22,0,0x43,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    for(i=0;i<3;++i) CHECK(transfer(&s,0xff,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==1);
    CHECK(transfer(&s,0xff,&tick)==0x10 && transfer(&s,0xff,&tick)==0x21);
    CHECK(command(&s,22,0,0x43,&tick)==4);
    CHECK(emu_sd_sector_read(&s,0,check)==EMU_OK && check[1]==0);
    CHECK(emu_sd_sector_read(&s,1,check)==EMU_OK && check[1]==0);
    CHECK(command(&s,25,0,0x03,&tick)==0);
    CHECK(transfer(&s,0xfd,&tick)==0xff);
    CHECK(command(&s,17,0,0x55,&tick)==0);
    for(i=0;i<516;++i) transfer(&s,0xff,&tick);
    CHECK(command(&s,59,0,0x91,&tick)==0 && !s.crc_enabled);
    emu_sd_close(&s);
    file=fopen(path,"rb"); CHECK(file!=NULL);
    CHECK(fread(bytes,1,sizeof bytes,file)==sizeof bytes && fclose(file)==0);
    for(i=0;i<sizeof bytes;++i) CHECK(bytes[i]==(uint8_t)i);
    CHECK(remove(path)==0);
}
static uint8_t fixture_crc7(const uint8_t *data,unsigned size)
{
    unsigned remainder=0;
    for(unsigned n=0;n<size*8;++n) {
        remainder=(remainder<<1)|((data[n/8]>>(7-n%8))&1u);
        if(remainder&128) remainder^=0x89;
    }
    for(unsigned n=0;n<7;++n) { remainder<<=1; if(remainder&128) remainder^=0x89; }
    return (uint8_t)((remainder<<1)|1);
}
static uint8_t csd_write(emu_sd *s,uint8_t data[16],emu_tick *tick,bool bad)
{
    const uint8_t cmd[]={0x5b,0,0,0,0}; unsigned crc=0;
    CHECK(command(s,27,0,fixture_crc7(cmd,5),tick)==0);
    transfer(s,0xfe,tick);
    for(unsigned i=0;i<16;++i) {
        transfer(s,data[i],tick); crc^=(unsigned)data[i]<<8;
        for(unsigned b=0;b<8;++b) crc=((crc<<1)^((crc&0x8000)?0x1021:0))&0xffff;
    }
    transfer(s,(uint8_t)(crc>>8),tick); transfer(s,(uint8_t)(crc^(bad?1:0)),tick);
    uint8_t response=transfer(s,0xff,tick); *tick+=300000; return response;
}
static void csd_read(emu_sd *s,uint8_t data[16],emu_tick *tick)
{
    const uint8_t cmd[]={0x49,0,0,0,0};
    CHECK(command(s,9,0,fixture_crc7(cmd,5),tick)==0);
    CHECK(transfer(s,0xff,tick)==0xff && transfer(s,0xff,tick)==0xfe);
    for(unsigned i=0;i<16;++i) data[i]=transfer(s,0xff,tick);
    transfer(s,0xff,tick); transfer(s,0xff,tick);
    CHECK(data[15]==fixture_crc7(data,15));
}
static void test_sd_csd(void)
{
    const char *path="jre8emu-csd.img"; uint8_t data[16],base[512]={0}; emu_sd s; emu_tick tick=0;
    FILE *f=fopen(path,"wbx"); CHECK(f);
    for(unsigned i=0;i<8;++i) CHECK(fwrite(base,1,512,f)==512);
    CHECK(!fclose(f)); emu_sd_init(&s); CHECK(emu_sd_open(&s,path)==EMU_OK);
    s.initialized=true; s.idle=false; s.startup_clocks=80; s.crc_enabled=true; emu_sd_select(&s,true);
    for(unsigned mode=0;mode<2;++mode) {
        s.sdsc=mode!=0; csd_read(&s,data,&tick);
        CHECK(data[0]==(mode?0:0x40) && data[1]==0x0e);
        CHECK(((data[4]<<4)|(data[5]>>4))==0x535); /* No lock class. */
        CHECK((((data[12]&3)<<2)|(data[13]>>6))==9 && (data[10]&64));
        data[14]=0x50; data[15]=fixture_crc7(data,15);
        emu_tick previous_busy=s.busy_until;
        CHECK(csd_write(&s,data,&tick,true)==0x0b && s.csd_flags==0x40 && s.busy_until==previous_busy);
        CHECK(csd_write(&s,data,&tick,false)==5 && s.csd_flags==0x50 && !s.writes && !s.written_blocks);
        CHECK(emu_sd_sector_write(&s,0,base)==EMU_INVALID);
        s.crc_enabled=false;
        CHECK(command(&s,24,0,1,&tick)==0x40);
        s.crc_enabled=true;
        data[14]=0x40; data[15]=fixture_crc7(data,15);
        CHECK(csd_write(&s,data,&tick,false)==5 && s.csd_flags==0x40);
        data[0]^=1; data[15]=fixture_crc7(data,15);
        CHECK(csd_write(&s,data,&tick,false)==0x0d && s.csd_flags==0x40 && (s.status2&0x80));
        const uint8_t status_cmd[]={0x4d,0,0,0,0};
        CHECK(command(&s,13,0,fixture_crc7(status_cmd,5),&tick)==0);
        CHECK(transfer(&s,0xff,&tick)==0x80 && !s.status2);
        csd_read(&s,data,&tick);
        /* CS release and power loss discard partial register payloads. */
        const uint8_t cmd[]={0x5b,0,0,0,0};
        CHECK(command(&s,27,0,fixture_crc7(cmd,5),&tick)==0);
        transfer(&s,0xfe,&tick); transfer(&s,0,&tick); emu_sd_select(&s,false); emu_sd_select(&s,true);
        CHECK(!s.program_csd && !s.write_pending && s.csd_flags==0x40);
        CHECK(command(&s,27,0,fixture_crc7(cmd,5),&tick)==0);
        transfer(&s,0xfe,&tick); transfer(&s,0,&tick);
        emu_sd_power(&s,false); emu_sd_power(&s,true);
        CHECK(!s.program_csd && !s.write_pending && s.csd_flags==0x40);
        s.initialized=true; s.idle=false; s.startup_clocks=80; s.crc_enabled=true; emu_sd_select(&s,true);
    }
    {
        const uint8_t unsupported[]={1,5,11,15,19,20,21,22,23,26,28,29,30,31,34,35,36,37,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,56,57,60,61,62,63};
        for(unsigned i=0;i<sizeof unsupported;++i) {
            uint8_t cmd[]={0x40,0,0,0,0}; cmd[0]|=unsupported[i];
            CHECK(command(&s,unsupported[i],0,fixture_crc7(cmd,5),&tick)==4);
            CHECK(!s.write_pending && !s.program_csd && !s.multi_read && !s.writes && s.csd_flags==0x40);
        }
    }
    s.sdsc=false; csd_read(&s,data,&tick); data[14]=0x60; data[15]=fixture_crc7(data,15);
    CHECK(csd_write(&s,data,&tick,false)==5 && s.csd_flags==0x60);
    data[14]=0x40; data[15]=fixture_crc7(data,15);
    CHECK(csd_write(&s,data,&tick,false)==0x0d && s.csd_flags==0x60);
    data[14]=0x20; data[15]=fixture_crc7(data,15);
    CHECK(csd_write(&s,data,&tick,false)==0x0d && s.csd_flags==0x60);
    emu_sd_power(&s,false); emu_sd_power(&s,true);
    CHECK(s.csd_flags==0x60 && !s.program_csd && emu_sd_sector_write(&s,0,base)==EMU_INVALID);
    emu_sd_close(&s); f=fopen(path,"rb"); CHECK(f);
    for(unsigned i=0;i<8;++i) {
        uint8_t check[512]; CHECK(fread(check,1,512,f)==512 && !memcmp(check,base,512));
    }
    CHECK(!fclose(f) && !remove(path));
}
static void test_sd_erase(void)
{
    const char *path="jre8emu-erase.img"; emu_sd s; emu_tick tick=0;
    uint8_t bytes[512],check[512]; unsigned i; FILE *file=fopen(path,"wbx"); CHECK(file);
    memset(bytes,0xa5,sizeof bytes);
    for(i=0;i<8;++i) CHECK(fwrite(bytes,1,sizeof bytes,file)==sizeof bytes);
    CHECK(!fclose(file)); emu_sd_init(&s); CHECK(emu_sd_open(&s,path)==EMU_OK);
    for(i=0;i<10;++i) transfer(&s,0xff,&tick);
    emu_sd_select(&s,true);
    CHECK(command(&s,0,0,0x95,&tick)==1);
    CHECK(command(&s,32,1,1,&tick)==1 && !s.erase_phase);
    CHECK(command(&s,55,0,1,&tick)==1 && command(&s,41,0x40000000,1,&tick)==0);
    CHECK(command(&s,33,3,1,&tick)==0x10 && !s.erase_phase);
    CHECK(command(&s,38,0,1,&tick)==0x10);
    CHECK(command(&s,32,1,1,&tick)==0);
    CHECK(command(&s,32,2,1,&tick)==0x10 && !s.erase_phase);
    CHECK(command(&s,32,3,1,&tick)==0 && command(&s,33,2,1,&tick)==0x40);
    CHECK(command(&s,32,8,1,&tick)==0x20);
    CHECK(command(&s,32,1,1,&tick)==0 && command(&s,33,8,1,&tick)==0x20);
    CHECK(command(&s,32,1,1,&tick)==0 && command(&s,16,512,1,&tick)==2 && !s.erase_phase);
    CHECK(command(&s,32,1,1,&tick)==0 && command(&s,13,0,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0 && s.erase_phase==1);
    emu_sd_select(&s,false); emu_sd_select(&s,true); /* Range survives CS. */
    CHECK(command(&s,33,3,1,&tick)==0 && command(&s,38,1,1,&tick)==0x40 && !s.erase_phase);
    s.write_protected=true;
    CHECK(command(&s,32,1,1,&tick)==0 && command(&s,33,3,1,&tick)==0);
    CHECK(command(&s,38,0,1,&tick)==0 && !s.writes && !s.busy_until);
    CHECK(command(&s,13,0,1,&tick)==0 && transfer(&s,0xff,&tick)==0x20);
    CHECK(command(&s,13,0,1,&tick)==0 && transfer(&s,0xff,&tick)==0);
    s.write_protected=false;
    memset(check,0x5a,sizeof check); CHECK(emu_sd_sector_write(&s,2,check)==EMU_OK);
    CHECK(command(&s,32,1,1,&tick)==0 && command(&s,33,3,1,&tick)==0);
    CHECK(command(&s,38,0,1,&tick)==0 && !s.erase_phase && s.writes==4);
    CHECK(transfer(&s,0xff,&tick)==0); tick=s.busy_until;
    CHECK(transfer(&s,0xff,&tick)==0xff);
    for(i=0;i<8;++i) {
        unsigned j; CHECK(emu_sd_sector_read(&s,i,check)==EMU_OK);
        for(j=0;j<512;++j) CHECK(check[j]==(i>=1 && i<=3?0:0xa5));
    }
    /* SDSC erase addresses discard sub-block bits. */
    s.sdsc=true;
    CHECK(command(&s,32,4*512+17,1,&tick)==0 && command(&s,33,4*512+511,1,&tick)==0);
    CHECK(command(&s,38,0,1,&tick)==0); tick=s.busy_until;
    CHECK(emu_sd_sector_read(&s,4,check)==EMU_OK && !check[0] && !check[511]);
    CHECK(command(&s,32,0,1,&tick)==0);
    emu_sd_power(&s,false); CHECK(!s.erase_phase && !s.erase_first && !s.erase_last && !s.status2);
    emu_sd_close(&s);
    file=fopen(path,"rb"); CHECK(file);
    for(i=0;i<8;++i) CHECK(fread(check,1,512,file)==512 && !memcmp(check,bytes,512));
    CHECK(!fclose(file) && !remove(path));
}
static void test_sd_persistence(void)
{
    const char *path="jre8emu-persist.img",*overlay="jre8emu-persist.ovl";
    static const uint8_t abc_digest[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,
        0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,
        0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    emu_sd s; emu_sha256 hash; uint8_t bytes[512]={0},check[512],digest[32];
    emu_tick tick=0; unsigned i; FILE *file=fopen(path,"wbx"); CHECK(file);
    for(i=0;i<8;++i) CHECK(fwrite(bytes,1,512,file)==512);
    CHECK(!fclose(file)); emu_sha256_init(&hash);
    emu_sha256_update(&hash,"a",1); emu_sha256_update(&hash,"bc",2);
    emu_sha256_finish(&hash,digest); CHECK(!memcmp(digest,abc_digest,32));
    emu_sd_init(&s); CHECK(emu_sd_open(&s,path)==EMU_OK);
    memset(bytes,0x5a,512); CHECK(emu_sd_sector_write(&s,3,bytes)==EMU_OK);
    CHECK(emu_sd_overlay_save(&s,path)==EMU_INVALID);
    CHECK(emu_sd_overlay_save(&s,overlay)==EMU_OK);
    emu_sd_close(&s); CHECK(emu_sd_open(&s,path)==EMU_OK);
    CHECK(emu_sd_sector_read(&s,3,check)==EMU_OK && check[0]==0);
    CHECK(emu_sd_overlay_load(&s,overlay)==EMU_OK);
    CHECK(emu_sd_sector_read(&s,3,check)==EMU_OK && !memcmp(check,bytes,512));
    file=fopen(overlay,"r+b"); CHECK(file && !fseek(file,52,SEEK_SET));
    CHECK(fputc(1,file)!=EOF && !fclose(file));
    CHECK(emu_sd_overlay_load(&s,overlay)==EMU_INVALID);
    CHECK(emu_sd_sector_read(&s,3,check)==EMU_OK && check[0]==0x5a);
    CHECK(emu_sd_overlay_save(&s,overlay)==EMU_OK); /* atomic replacement */
    emu_sd_overlay_discard(&s); CHECK(emu_sd_sector_read(&s,3,check)==EMU_OK && check[0]==0);
    s.initialized=true; s.idle=false; s.startup_clocks=80; emu_sd_select(&s,true);
    CHECK(command(&s,18,0,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    for(i=0;i<514;++i) transfer(&s,0xff,&tick);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    CHECK(command(&s,12,0,1,&tick)==0 && !s.multi_read);
    CHECK(command(&s,18,0,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    /* MOSI's six-byte stop command must not suppress the outgoing data stream. */
    CHECK(transfer(&s,0x4c,&tick)==0);
    for(i=0;i<4;++i) CHECK(transfer(&s,0,&tick)==0);
    CHECK(transfer(&s,1,&tick)==0 && !s.multi_read);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0);
    s.sdsc=true;
    CHECK(command(&s,9,0,1,&tick)==0);
    CHECK(transfer(&s,0xff,&tick)==0xff && transfer(&s,0xff,&tick)==0xfe);
    for(i=0;i<16;++i) check[i]=transfer(&s,0xff,&tick);
    transfer(&s,0xff,&tick); transfer(&s,0xff,&tick);
    {
        uint32_t size=((uint32_t)(check[6]&3)<<10)|((uint32_t)check[7]<<2)|(check[8]>>6);
        unsigned multiplier=((check[9]&3)<<1)|(check[10]>>7);
        CHECK((check[0]>>6)==0 && (check[5]&15)==9 && ((size+1)<<(multiplier+2))==s.sectors);
    }
    CHECK(command(&s,17,1,1,&tick)==0x40);
    CHECK(command(&s,17,512,1,&tick)==0);
    for(i=0;i<516;++i) transfer(&s,0xff,&tick);
    s.write_protected=true; CHECK(command(&s,24,512,1,&tick)==0x40);
    s.write_protected=false; CHECK(command(&s,24,512,1,&tick)==0);
    memset(bytes,0x66,sizeof bytes); CHECK(emu_sd_sector_write(&s,7,bytes)==EMU_OK);
    transfer(&s,0xfe,&tick); transfer(&s,0x99,&tick);
    emu_sd_power(&s,false); CHECK(transfer(&s,0xff,&tick)==0xff);
    emu_sd_power(&s,true); CHECK(!s.initialized && !s.write_pending);
    CHECK(emu_sd_sector_read(&s,1,check)==EMU_OK && check[0]==0);
    CHECK(emu_sd_sector_read(&s,7,check)==EMU_OK && check[0]==0x66);
    emu_sd_close(&s);
    file=fopen(path,"r+b"); CHECK(file && fputc(1,file)!=EOF && !fclose(file));
    CHECK(emu_sd_open(&s,path)==EMU_OK);
    CHECK(emu_sd_overlay_load(&s,overlay)==EMU_INVALID && !s.overlay);
    emu_sd_close(&s); CHECK(!remove(path) && !remove(overlay));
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
static void rtc_write(emu_rtc *r,uint8_t address,uint8_t value)
{
    start(r); CHECK(send(r,0xde) && send(r,address) && send(r,value)); stop(r);
}
static void test_rtc_extended(void)
{
    emu_rtc r; uint8_t second_before;
    emu_rtc_init(&r);
    rtc_write(&r,1,0xff); CHECK(r.regs[1]==0x7f);
    rtc_write(&r,9,0xff); CHECK(r.regs[9]==0);
    rtc_write(&r,0x18,0xff); CHECK(r.regs[0x18]==0);
    rtc_write(&r,1,0x59); rtc_write(&r,0,0xd9);
    start(&r); CHECK(send(&r,0xde) && send(&r,0)); start(&r); CHECK(send(&r,0xdf));
    second_before=get(&r,true); CHECK(second_before==0xd9);
    emu_rtc_advance(&r,1000000000);
    CHECK(r.regs[1]==0 && get(&r,false)==0x59); stop(&r); /* coherent burst */
    rtc_write(&r,0x0a,1); rtc_write(&r,0x0d,0); rtc_write(&r,7,0x10);
    CHECK(emu_rtc_mfp(&r)); emu_rtc_advance(&r,2000000000);
    CHECK((r.regs[0x0d]&8) && !emu_rtc_mfp(&r));
    rtc_write(&r,0x0d,0); CHECK(emu_rtc_mfp(&r));
    rtc_write(&r,7,0x40); CHECK(!emu_rtc_mfp(&r));
    emu_rtc_advance(&r,2500000000); CHECK(emu_rtc_mfp(&r));
    rtc_write(&r,3,0x0f); rtc_write(&r,0x20,0xa5);
    emu_rtc_power(&r,false,true); CHECK(r.regs[3]&0x10);
    start(&r); CHECK(!send(&r,0xde)); stop(&r); /* backup disables I2C */
    emu_rtc_advance(&r,3500000000); emu_rtc_power(&r,true,true);
    CHECK((r.regs[3]&0x10) && r.regs[0x20]==0xa5 && r.regs[0x18]==0);
    CHECK(r.regs[0x1f]!=0); rtc_write(&r,3,0xff);
    CHECK(!(r.regs[3]&0x10) && r.regs[0x1f]==0);
    emu_rtc_power(&r,false,false); CHECK(r.regs[0x20]==0 && !(r.regs[0]&0x80));
    emu_rtc_power(&r,true,true); rtc_write(&r,0,0x80);
    rtc_write(&r,8,0xff); emu_rtc_advance(&r,r.now+60000000000);
    CHECK(r.fraction==7751464); /* 254/32768 seconds, integer-ns profile */
    rtc_write(&r,0,0x80); rtc_write(&r,8,0x7f);
    emu_rtc_advance(&r,r.now+60000000000); CHECK(r.fraction==992248536);
    {
        emu_rtc wave;
        emu_rtc_init(&wave); emu_rtc_advance(&wave,750000000);
        rtc_write(&wave,0,0x80); rtc_write(&wave,7,0x40);
        CHECK(!emu_rtc_mfp(&wave)); /* divider restarts independently of host time */
        emu_rtc_advance(&wave,wave.now+500000000); CHECK(emu_rtc_mfp(&wave));
        rtc_write(&wave,0,0); emu_rtc_advance(&wave,wave.now+750000000); CHECK(!emu_rtc_mfp(&wave));
        rtc_write(&wave,0,0x80); CHECK(!emu_rtc_mfp(&wave));
        rtc_write(&wave,8,0xff); emu_rtc_advance(&wave,wave.now+60000000000);
        emu_rtc_advance(&wave,wave.now+495000000); CHECK(emu_rtc_mfp(&wave));
        rtc_write(&wave,7,0x42); CHECK(emu_rtc_mfp(&wave)); /* trimmed 8192-Hz phase */
        rtc_write(&wave,7,0x43); /* untrimmed direct oscillator output */
        CHECK(!emu_rtc_mfp(&wave)); /* 0.495 s is in the low half of this profile */
    }
}
static void gpio_write(emu_gpio *g,uint8_t reg,uint8_t data)
{ CHECK(emu_gpio_access(g,reg,EMU_WRITE,&data)==EMU_OK); }
static void lcd_write_now(emu_gpio *g,uint8_t data,bool rs)
{
    unsigned shift; uint8_t control=rs?0x20:0;
    gpio_write(g,3,0x81);
    for(shift=0;shift<2;++shift) {
        gpio_write(g,0,(uint8_t)((data>>(shift?0:4))&15));
        gpio_write(g,2,(uint8_t)(control|0x80)); gpio_write(g,2,control);
    }
}
static void lcd_write_byte(emu_gpio *g,uint8_t data,bool rs)
{ emu_gpio_advance(g,g->now+2000000); lcd_write_now(g,data,rs); }
static uint8_t lcd_read_byte(emu_gpio *g,bool rs)
{
    uint8_t hi,lo,control=(uint8_t)(0x40|(rs?0x20:0));
    gpio_write(g,3,0x91);
    gpio_write(g,2,(uint8_t)(control|0x80)); hi=emu_gpio_peek(g,0)&15;
    gpio_write(g,2,control);
    gpio_write(g,2,(uint8_t)(control|0x80)); lo=emu_gpio_peek(g,0)&15;
    gpio_write(g,2,control); return (uint8_t)((hi<<4)|lo);
}
static void test_lcd_bus(void)
{
    emu_gpio g,before; uint8_t address;
    emu_gpio_init(&g); g.lcd_four_bit=true;
    lcd_write_byte(&g,0x28,false); /* two-line, four-bit interface */
    lcd_write_byte(&g,0xa7,false); lcd_write_byte(&g,'X',true);
    CHECK(g.lcd_ddram[0x27]=='X' && g.lcd_address==0x40);
    CHECK(lcd_read_byte(&g,false)&0x80); /* status never advances AC */
    CHECK(g.lcd_address==0x40);
    lcd_write_byte(&g,0xa7,false); emu_gpio_advance(&g,g.now+40000);
    CHECK(lcd_read_byte(&g,true)=='X' && g.lcd_address==0x40);
    lcd_write_byte(&g,0x04,false); lcd_write_byte(&g,0xc0,false);
    lcd_write_byte(&g,'Y',true); CHECK(g.lcd_address==0x27);
    lcd_write_byte(&g,0x7f,false); lcd_write_byte(&g,0xff,true);
    CHECK(g.lcd_cgram[63]==31 && g.lcd_address==62);
    lcd_write_byte(&g,0x06,false); lcd_write_byte(&g,0x7f,false);
    lcd_write_byte(&g,7,true); CHECK(g.lcd_address==0);
    lcd_write_byte(&g,0x80,false); address=g.lcd_address;
    lcd_write_byte(&g,0x18,false); CHECK(g.lcd_shift==1 && g.lcd_address==address);
    lcd_write_byte(&g,0x1c,false); CHECK(g.lcd_shift==0);
    lcd_write_byte(&g,0x07,false); lcd_write_byte(&g,'Z',true);
    CHECK(g.lcd_shift==1 && g.lcd_address==1);
    lcd_write_byte(&g,0x03,false); CHECK(g.lcd_shift==0 && g.lcd_ddram[0]=='Z');
    lcd_write_byte(&g,0x01,false); CHECK(g.lcd_ddram[0]==' ' && g.lcd_address==0);
    lcd_write_now(&g,'!',true); lcd_write_now(&g,0xa0,false);
    CHECK(g.lcd_ddram[0]==' ' && g.lcd_address==0); /* complete busy writes are ignored */
    CHECK(lcd_read_byte(&g,false)&128); CHECK(lcd_read_byte(&g,true)==' ' && g.lcd_address==0);
    emu_gpio_advance(&g,g.lcd_busy); CHECK(!(lcd_read_byte(&g,false)&128));
    before=g; (void)emu_gpio_peek(&g,0); CHECK(!memcmp(&g,&before,sizeof g));
    lcd_write_byte(&g,0x20,false); lcd_write_byte(&g,0xcf,false);
    lcd_write_byte(&g,'S',true); CHECK(g.lcd_address==0);
    emu_gpio_reset(&g); CHECK(g.lcd_ddram[0x4f]=='S'); /* board reset is not LCD power removal */
}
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
    test_vera(); test_sd(); test_sd_csd(); test_sd_erase(); test_sd_persistence(); test_rtc(); test_rtc_extended(); test_gpio(); test_lcd_bus();
    puts("PASS: VERA ports/SPI deadlines, SD protocol/CRC/overlay, RTC I2C/rollover, 8255/adapter transport");
    return 0;
}
