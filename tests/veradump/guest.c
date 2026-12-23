/* Execute the real COM files through the existing OS/UART. Only the JP1 flash
 * endpoint is a local test double; trace asserts every first SPI opcode is a
 * read and prevents the SD endpoint from completing flash transactions. */
#include "jre8emu/runner.h"
#include "jre8emu/snapshot.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x);exit(1); } } while(0)
static emu_machine *m;
static emu_runner r;
static emu_host_input input;
static unsigned char serial[1048576];
static unsigned used,at;
static bool flash,selected,absent;
static unsigned opcode,phase,commands,reads,id_kind;
static uint32_t address;
static uint32_t le32(const unsigned char *p) { return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static void put32(unsigned char *p,uint32_t v) { for(unsigned i=0;i<4;++i) { p[i]=(unsigned char)v; v>>=8; } }
static uint32_t crc(const unsigned char *p,unsigned size) {
    uint32_t v=0xffffffff;
    while(size--) { v^=*p++; for(unsigned i=0;i<8;++i) v=(v>>1)^((v&1)?0xedb88320:0); }
    return ~v;
}
static unsigned char pattern(uint32_t a) { return (unsigned char)((a*37)^(a>>8)^0xa5); }
static void output(void *ctx,emu_tick tick,uint8_t value) { (void)ctx;(void)tick;CHECK(used<sizeof serial);serial[used++]=value; }
static bool contains(unsigned offset,const char *text) {
    size_t n=strlen(text); for(unsigned i=offset;i+n<=used;++i) if(!memcmp(serial+i,text,n)) return true; return false;
}
static void cycles(uint64_t n) { CHECK(emu_runner_cycles(&r,n)==EMU_OK); }
static void wait_text(unsigned offset,const char *text) {
    uint64_t begin=r.cycles;
    while(!contains(offset,text) && r.cycles-begin<UINT64_C(150000000)) cycles(10000);
    if(!contains(offset,text)) { fprintf(stderr,"Missing %s; PC=%04X\n",text,emu_cpu_inspect(r.cpu).pc); fwrite(serial+offset,1,used-offset,stderr); }
    CHECK(contains(offset,text));
}
static void spi_trace(void *ctx,const emu_cpu_cycle *cycle,emu_result result) {
    (void)ctx; CHECK(result==EMU_OK);
    if(!flash || !cycle->active || cycle->bus.direction!=EMU_WRITE) return;
    unsigned reg;
    if(m->board->id==EMU_6502) {
        if(cycle->bus.space!=EMU_MEMORY || cycle->bus.address<0xfe60 || cycle->bus.address>0xfe7f) return;
        reg=cycle->bus.address-0xfe60;
    } else {
        if(cycle->bus.space!=EMU_IO || (cycle->bus.address&255)<0x60 || (cycle->bus.address&255)>0x7f) return;
        reg=(cycle->bus.address&255)-0x60;
    }
    unsigned byte=cycle->bus.data;
    if(reg==31) { CHECK(byte==0 || byte==1); selected=(byte&1)!=0; if(selected) phase=0; }
    if(reg!=30) return;
    CHECK(selected); unsigned char value=255;
    if(!phase) { CHECK(byte==3 || byte==0x9f); opcode=byte; address=0; ++commands; }
    else if(opcode==0x9f) {
        unsigned char id[]={0xef,0x40,0x15};
        if(id_kind==5) { id[0]=0xc2; id[1]=0x20; }
        if(id_kind==6) id[2]=0x19;
        CHECK(byte==255 && phase<=3); if(!absent) value=id[phase-1];
    } else if(phase<=3) address=(address<<8)|byte;
    else { CHECK(byte==255 && address<0x200000); value=pattern(address++); ++reads; }
    ++phase;
    m->vera.spi_busy=false; m->vera.spi_received=value;
}
static void control(unsigned type,uint32_t seq,const unsigned char *payload,unsigned length,bool damage) {
    unsigned char bytes[23]={74,56,86,70}; CHECK(length<=8);
    bytes[4]=(unsigned char)type; put32(bytes+5,seq); bytes[9]=(unsigned char)length;
    if(length) memcpy(bytes+11,payload,length);
    put32(bytes+11+length,crc(bytes,11+length)); if(damage) bytes[14+length]^=1;
    /* Match the production PC writer's eight-byte chunks and 5 ms gap.
     * Back-to-back stale ACK/retry frames must follow the same FIFO policy
     * at fast rates rather than creating an unrealistic 30-byte burst. */
    for(unsigned offset=0;offset<15+length;offset+=8) {
        unsigned count=15+length-offset; if(count>8) count=8;
        CHECK(emu_uart_queue_input(&m->uart,bytes+offset,count,m->now)==EMU_OK);
        cycles(50000);
    }
}
static unsigned packet(unsigned char out[275],FILE *transcript) {
    uint64_t begin=r.cycles;
    for(;;) {
        while(at+4<=used && memcmp(serial+at,"J8VF",4)) ++at;
        if(at+11<=used) {
            unsigned len=serial[at+9]+256u*serial[at+10]; CHECK(len<=260);
            if(at+15+len<=used) {
                unsigned size=len+15; memcpy(out,serial+at,size); at+=size;
                CHECK(le32(out+size-4)==crc(out,size-4));
                CHECK(fwrite(out,1,size,transcript)==size); return len;
            }
        }
        if(r.cycles-begin>=UINT64_C(20000000)) {
            FILE *dump=fopen("timeout.serial","wb"); CHECK(dump);
            CHECK(fwrite(serial,1,used,dump)==used && !fclose(dump));
            dump=fopen("timeout.ram","wb"); CHECK(dump);
            CHECK(fwrite(m->ram,1,EMU_RAM_SIZE,dump)==EMU_RAM_SIZE && !fclose(dump));
            CHECK(emu_snapshot_save(&r,&input,"timeout.state")==EMU_OK);
            fprintf(stderr,"Packet timeout: PC=%04X used=%u at=%u SPI=%u reads=%u RX=%u pending=%u overrun=%u\n",
                emu_cpu_inspect(r.cpu).pc,used,at,commands,reads,m->uart.rx_count,m->uart.input_count,m->uart.overrun);
            for(unsigned k=0;k<used && k<100;++k) fprintf(stderr,"%02X ",serial[k]);
            fputc('\n',stderr); exit(1);
        }
        cycles(1000);
    }
}
static void scenario(const char *root,const char *name,unsigned kind,unsigned divisor) {
    unsigned char request[8],frame[275],old[275],expected[65793]; char path[2048];
    uint32_t start_address=kind==7?0x1ff80:499,total=kind==7?65793:769;
    CHECK(emu_snapshot_load(&r,&input,"ready.state")==EMU_OK);
    used=at=0; commands=reads=0; phase=0; selected=false; absent=kind==1; id_kind=kind; flash=false; r.trace=spi_trace;
    CHECK(m->uart.dll==3 && !m->uart.dlm);
    if(divisor!=3) {
        unsigned char speed=4;
        control(21,0,&speed,1,false); cycles(150000);
        CHECK(m->uart.dll==3 && !contains(0,"BAUD_SWITCH") && !commands);
        speed=(unsigned char)divisor;
        control(21,1,&speed,1,false); cycles(150000); CHECK(m->uart.dll==3);
        control(21,0,&speed,1,true); cycles(150000); CHECK(m->uart.dll==3);
        control(21,0,&speed,1,false);
        wait_text(0,"VERADUMP1 BAUD_SWITCH\n"); cycles(10000);
        CHECK(m->uart.dll==divisor && !m->uart.dlm && !commands);
        for(unsigned retry=0;retry<2;++retry) {
            unsigned mark=used; control(22,0,NULL,0,false);
            wait_text(mark,"VERADUMP1 BAUD_READY\n");
        }
    }
    flash=true;
    uint64_t sd_reads=m->vera.card.reads,sd_writes=m->vera.card.writes;
    snprintf(path,sizeof path,"%s/%s.bin",root,name); FILE *f=fopen(path,"wbx"); CHECK(f);
    put32(request,kind==2?0x1ffff6:start_address); put32(request+4,kind==2?11:total);
    control(16,0,request,8,true); cycles(150000); CHECK(!commands); /* Bad request CRC is ignored. */
    if(kind==4) control(19,0,NULL,0,false); else control(16,0,request,8,false);
    unsigned size=0,blocks=0;
    if(kind==1 || kind==2 || kind==5 || kind==6) {
        unsigned length=packet(frame,f); CHECK(length>0 && frame[4]==4); CHECK(!reads);
        frame[11+length]=0;
        if(kind==1) CHECK(strstr((char*)frame+11,"FF FF FF"));
        if(kind==5) CHECK(strstr((char*)frame+11,"C2 20 15"));
        if(kind==6) CHECK(strstr((char*)frame+11,"EF 40 19"));
    }
    else if(kind!=4) {
        CHECK(packet(frame,f)==16 && frame[4]==1 && !le32(frame+5));
        CHECK(le32(frame+15)==0x200000 && le32(frame+19)==start_address && le32(frame+23)==total);
        memcpy(old,frame,31);
        control(16,0,request,8,false); CHECK(packet(frame,f)==16 && !memcmp(frame,old,31)); /* Lost header response. */
        control(17,0,NULL,0,false);
        for(unsigned seq=1;size<total;++seq) {
            unsigned n=total-size>256?256:total-size;
            CHECK(packet(frame,f)==n+4 && frame[4]==2 && le32(frame+5)==seq && le32(frame+11)==start_address+size);
            for(unsigned i=0;i<n;++i) { expected[size+i]=pattern(start_address+size+i); CHECK(frame[15+i]==expected[size+i]); }
            ++blocks;
            if(kind==3) { control(19,seq,NULL,0,false); break; }
            unsigned before=reads;
            memcpy(old,frame,n+19);
            if(seq==1) {
                control(17,seq,NULL,0,true); cycles(150000); CHECK(reads==before);
                control(18,seq,NULL,0,false); CHECK(packet(frame,f)==n+4 && !memcmp(old,frame,n+19)); CHECK(reads==before);
            }
            if(seq==2) { control(17,seq-1,NULL,0,false); control(18,seq,NULL,0,false);
                CHECK(packet(frame,f)==n+4 && !memcmp(old,frame,n+19)); CHECK(reads==before); }
            control(17,seq,NULL,0,false); size+=n;
        }
        if(kind==0 || kind==7) {
            CHECK(blocks==(total+255)/256 && reads==total);
            CHECK(packet(frame,f)==8 && frame[4]==3 && le32(frame+5)==blocks+1 && le32(frame+11)==total && le32(frame+15)==crc(expected,total));
            control(18,blocks+1,NULL,0,false); CHECK(packet(frame,f)==8 && frame[4]==3);
            control(17,blocks+1,NULL,0,false);
        }
    }
    CHECK(!fclose(f)); wait_text(0,"VERADUMP1 OPEN_JP1");
    CHECK(!selected && m->vera.card.reads==sd_reads && m->vera.card.writes==sd_writes);
    unsigned before=commands; cycles(200000);
    CHECK(commands==before && !contains(0,"VERADUMP1 DONE") && !contains(0,"A:\\>"));
    /* Invalid/early OPEN confirmation cannot release the resident app. */
    control(20,1,NULL,0,false); cycles(100000); CHECK(!contains(0,"VERADUMP1 DONE"));
    flash=false; control(20,0,NULL,0,false);
    wait_text(0,"VERADUMP1 DONE"); wait_text(0,"A:\\>");
    CHECK(m->uart.dll==3 && !m->uart.dlm && m->uart.lcr==3);
    unsigned start=used;
    const char *dir="DIR\r";
    for(unsigned i=0;dir[i];++i) { CHECK(emu_uart_queue_input(&m->uart,(const uint8_t*)dir+i,1,m->now)==EMU_OK); cycles(100000); }
    wait_text(start," entries"); wait_text(start,"A:\\>");
    CHECK(!m->vera.card.writes && !m->uart.overrun);
    printf("PASS: %s %s; CRC/retry, read-only SPI, resident hold and restored DIR\n",m->board->name,name); fflush(stdout);
}
int main(int argc,char **argv) {
    CHECK(argc==5); m=malloc(sizeof *m); CHECK(m); emu_machine_init(m,emu_board_find(argv[1]));
    CHECK(emu_rom_load(m,argv[2])==EMU_OK && emu_sd_open(&m->vera.card,argv[3])==EMU_OK);
    m->uart.output=output; CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
    wait_text(0,"A:\\>");
    const char *text="VERADUMP\r";
    for(unsigned i=0;text[i];++i) { CHECK(emu_uart_queue_input(&m->uart,(const uint8_t*)text+i,1,m->now)==EMU_OK); cycles(100000); }
    wait_text(0,"VERADUMP1 READY");
    while(m->uart.tx_busy || m->uart.tx_count) cycles(1000);
    CHECK(emu_snapshot_save(&r,&input,"ready.state")==EMU_OK);
    const char *names[]={"success","absent","range","abort","cancel-before-start","unknown-chip","address-width","long-range"};
    for(unsigned i=0;i<8;++i) scenario(argv[4],names[i],i,3);
    scenario(argv[4],"57600-success",0,2);
    scenario(argv[4],"115200-success",0,1);
    scenario(argv[4],"115200-abort",3,1);
    scenario(argv[4],"115200-cancel",4,1);
    scenario(argv[4],"115200-long-range",7,1);
    CHECK(!remove("ready.state")); emu_runner_destroy(&r); emu_machine_destroy(m); free(m); return 0;
}
