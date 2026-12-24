/* Real COM/OS/UART/FAT/SPI integration. Independent host CRC and FAT reader. */
#include "jre8emu/runner.h"
#include "jre8emu/snapshot.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"%s:%d: %s PC=%04X\n",__FILE__,__LINE__,#x,emu_cpu_inspect(r.cpu).pc);exit(1);}}while(0)
static emu_machine *m;
static emu_runner r;
static emu_host_input input;
static unsigned char serial[1048576],data[65535],sector[512];
static unsigned used,at;
static uint32_t get32(const unsigned char *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static unsigned get16(const unsigned char *p){return p[0]+256u*p[1];}
static void put32(unsigned char *p,uint32_t v){for(unsigned i=0;i<4;++i){p[i]=(unsigned char)v;v>>=8;}}
static uint32_t crc(const unsigned char *p,unsigned n){uint32_t v=0xffffffff;while(n--){v^=*p++;for(unsigned i=0;i<8;++i)v=(v>>1)^((v&1)?0xedb88320:0);}return ~v;}
static void output(void *ctx,emu_tick tick,uint8_t v){(void)ctx;(void)tick;CHECK(used<sizeof serial);serial[used++]=v;}
static void cycles(uint64_t n){CHECK(emu_runner_cycles(&r,n)==EMU_OK);}
static bool contains(unsigned start,const char *s){size_t n=strlen(s);for(unsigned i=start;i+n<=used;++i)if(!memcmp(serial+i,s,n))return true;return false;}
static void wait_text(unsigned start,const char *s){uint64_t begin=r.cycles;while(!contains(start,s)&&r.cycles-begin<UINT64_C(180000000))cycles(10000);if(!contains(start,s)){fwrite(serial+start,1,used-start,stderr);}CHECK(contains(start,s));}
static void shell(const char *s){for(;*s;++s){CHECK(emu_uart_queue_input(&m->uart,(const uint8_t*)s,1,m->now)==EMU_OK);cycles(100000);}}
static void send(unsigned type,uint32_t seq,const unsigned char *payload,unsigned n,bool damaged){
    unsigned char bytes[275]={74,56,86,70}; CHECK(n<=260);bytes[4]=(unsigned char)type;put32(bytes+5,seq);bytes[9]=(unsigned char)n;bytes[10]=(unsigned char)(n>>8);
    if(n)memcpy(bytes+11,payload,n);put32(bytes+11+n,crc(bytes,11+n));if(damaged)bytes[14+n]^=1;
    for(unsigned offset=0;offset<n+15;offset+=8){unsigned count=n+15-offset;if(count>8)count=8;CHECK(emu_uart_queue_input(&m->uart,bytes+offset,count,m->now)==EMU_OK);cycles(50000);}
}
static unsigned packet(unsigned char out[275]){
    uint64_t begin=r.cycles;
    for(;;){
        while(at+4<=used&&memcmp(serial+at,"J8VF",4))++at;
        if(at+11<=used){unsigned n=get16(serial+at+9);CHECK(n<=260);if(at+n+15<=used){memcpy(out,serial+at,n+15);at+=n+15;CHECK(get32(out+11+n)==crc(out,11+n));return n;}}
        if(r.cycles-begin>=UINT64_C(180000000)){
            FILE *f=fopen("timeout.ram","wb");CHECK(f);CHECK(fwrite(m->ram,1,EMU_RAM_SIZE,f)==EMU_RAM_SIZE);CHECK(!fclose(f));
            f=fopen("timeout.serial","wb");CHECK(f);CHECK(fwrite(serial,1,used,f)==used);CHECK(!fclose(f));
            fprintf(stderr,"Packet timeout: used=%u at=%u RX=%u pending=%u overrun=%u writes=%llu\n",used,at,m->uart.rx_count,m->uart.input_count,m->uart.overrun,(unsigned long long)m->vera.card.writes);
            CHECK(false);
        }
        cycles(1000);
    }
}
static void read_sector(uint32_t lba,unsigned char *out){CHECK(emu_sd_sector_read(&m->vera.card,lba,out)==EMU_OK);}
static uint32_t fat_hash(void){unsigned char fats[131072];read_sector(0,sector);unsigned reserved=get16(sector+14),count=get16(sector+22);CHECK(count*1024<=sizeof fats);for(unsigned i=0;i<count*2;++i)read_sector(reserved+i,fats+i*512);return crc(fats,count*1024);}
static bool find_entry(const char *name,unsigned cluster,unsigned char entry[32]){
    unsigned char b[512];read_sector(0,b);unsigned reserved=get16(b+14),spf=get16(b+22),root=reserved+b[16]*spf,root_sectors=(get16(b+17)+15)/16,data_start=root+root_sectors,spc=b[13];
    uint32_t first=cluster?data_start+(cluster-2)*spc:root;unsigned count=cluster?spc:root_sectors;
    for(unsigned i=0;i<count;++i){read_sector(first+i,b);for(unsigned j=0;j<512;j+=32){if(!b[j])return false;if(!memcmp(b+j,name,11)){memcpy(entry,b+j,32);return true;}}}return false;
}
static void verify_file(const char *name,bool nested,const unsigned char *expected,unsigned length,bool exists){
    unsigned char entry[32],b[512];unsigned dir=0;
    if(nested){CHECK(find_entry("OS         ",0,entry));dir=get16(entry+26);}
    bool found=find_entry(name,dir,entry);CHECK(found==exists);if(!exists)return;
    CHECK(get32(entry+28)==length);unsigned cluster=get16(entry+26);
    read_sector(0,b);unsigned reserved=get16(b+14),spf=get16(b+22),data_start=reserved+b[16]*spf+(get16(b+17)+15)/16,spc=b[13],offset=0;
    while(offset<length){CHECK(cluster>=2&&cluster<0xfff8);for(unsigned j=0;j<spc&&offset<length;++j){read_sector(data_start+(cluster-2)*spc+j,b);unsigned n=length-offset;if(n>512)n=512;CHECK(!memcmp(b,expected+offset,n));offset+=n;}read_sector(reserved+cluster/256,b);cluster=get16(b+(cluster%256)*2);}
    CHECK(!length||cluster>=0xfff8);
}
static void mirrors(void){unsigned char a[512],b[512];read_sector(0,a);unsigned start=get16(a+14),spf=get16(a+22);for(unsigned i=0;i<spf;++i){read_sector(start+i,a);read_sector(start+spf+i,b);CHECK(!memcmp(a,b,512));}}
enum {CREATE,REPLACE,REFUSE,EMPTY,DAMAGE,SEQUENCE,DUPLICATE,ABORT_DATA,FILE_CRC,ABORT_COMMIT,LOST_DONE,TOO_LARGE,TIMEOUT,NESTED,READONLY,DISK_ERROR,MAXIMUM,BOUNDARY,START_DAMAGE,COMMIT_CRC,CANCEL_DONE};
static void scenario(unsigned kind,const char *label){
    CHECK(emu_snapshot_load(&r,&input,"shell.state")==EMU_OK);used=at=0;
    bool old=kind==REPLACE||kind==REFUSE||kind==ABORT_DATA||kind==FILE_CRC||kind==ABORT_COMMIT||kind==TIMEOUT||kind==DISK_ERROR||kind==COMMIT_CRC;
    bool nested=kind==NESTED;
    unsigned length=kind==EMPTY?0:kind==MAXIMUM?65535:kind==BOUNDARY?512:kind==REPLACE?1025:769;
    const char *target=kind==READONLY?"LOCK.BIN":old?"OLD.BIN":nested?"A:/OS/NEW.BIN":"NEW.BIN";
    char command[128];snprintf(command,sizeof command,"SDRECV %s%s\r",target,old&&kind!=REFUSE?" /Y":"");
    uint32_t before_fat=fat_hash();shell(command);wait_text(0,"J8SD1 READY\n");
    unsigned char metadata[8],frame[275];uint32_t checksum=crc(data,length);put32(metadata,kind==TOO_LARGE?65536:length);put32(metadata+4,kind==FILE_CRC?checksum^1:checksum);send(48,0,metadata,8,kind==START_DAMAGE);
    bool injected=false,success=false;unsigned requests=0,previous=0,previous_count=0;
    for(;;){
        unsigned n=packet(frame);unsigned type=frame[4];uint32_t offset=get32(frame+5);
        if(type==54){CHECK(kind==START_DAMAGE);send(48,0,metadata,8,false);continue;}
        if(type==49){CHECK(n==2);unsigned count=get16(frame+11);CHECK(count&&count<=256&&offset+count<=length);++requests;
            if(kind==TIMEOUT&&offset>=512)continue;
            if(!injected&&(kind==DAMAGE||kind==SEQUENCE)){send(50,offset+(kind==SEQUENCE),data+offset,count,kind==DAMAGE);injected=true;continue;}
            if(!injected&&kind==DUPLICATE&&offset){send(50,previous,data+previous,previous_count,false);injected=true;continue;}
            if(kind==ABORT_DATA&&offset>=512){send(56,0,NULL,0,false);continue;}
            if(kind==DISK_ERROR&&offset>=512)m->vera.card.write_protected=true;
            send(50,offset,data+offset,count,false);previous=offset;previous_count=count;
        }else if(type==51){CHECK(n==4&&offset==length&&get32(frame+11)==checksum);if(kind==COMMIT_CRC)frame[11]^=1;send(kind==ABORT_COMMIT?56:52,kind==ABORT_COMMIT?0:length,kind==ABORT_COMMIT?NULL:frame+11,kind==ABORT_COMMIT?0:4,false);
        }else {CHECK(type==53&&n==5);success=frame[11]==0;if(success)CHECK(offset==length&&get32(frame+12)==checksum);
            if(kind==LOST_DONE){uint64_t writes=m->vera.card.writes;unsigned char value[4];put32(value,checksum);send(52,length,value,4,false);CHECK(packet(frame)==5&&frame[4]==53&&frame[11]==0);CHECK(writes==m->vera.card.writes);}
            if(kind==CANCEL_DONE){uint64_t writes=m->vera.card.writes;send(56,0,NULL,0,false);cycles(2000000);CHECK(!contains(0,"A:\\>"));CHECK(packet(frame)==5&&frame[4]==53&&frame[11]==0);CHECK(writes==m->vera.card.writes);}
            send(55,0,NULL,0,false);break;
        }
    }
    wait_text(0,"A:\\>");m->vera.card.write_protected=false;
    bool expected_success=kind==CREATE||kind==REPLACE||kind==EMPTY||kind==DAMAGE||kind==SEQUENCE||kind==DUPLICATE||kind==LOST_DONE||kind==NESTED||kind==MAXIMUM||kind==BOUNDARY||kind==START_DAMAGE||kind==CANCEL_DONE;
    CHECK(success==expected_success);CHECK(!m->uart.overrun);CHECK(m->uart.dll==3&&!m->uart.dlm&&m->uart.lcr==3);
    if(kind==READONLY)verify_file("LOCK    BIN",false,(const unsigned char*)"locked",6,true);
    else if(success)verify_file(old?"OLD     BIN":"NEW     BIN",nested,data,length,true);
    else verify_file(old?"OLD     BIN":"NEW     BIN",false,(const unsigned char*)"original",8,old);
    if(!success&&kind!=DISK_ERROR)CHECK(fat_hash()==before_fat);
    mirrors();unsigned start=used;shell("ECHO READY\r");wait_text(start,"READY\r\n");wait_text(start,"A:\\>");
    printf("PASS: %s %s (%u requests, destination bytes, FAT mirrors, UART/shell restored)\n",m->board->name,label,requests);fflush(stdout);
}
int main(int argc,char **argv){
    CHECK(argc==4||argc==5);for(unsigned i=0;i<sizeof data;++i)data[i]=(unsigned char)((i*37)^(i>>8)^0xa5);
    m=malloc(sizeof *m);CHECK(m);emu_machine_init(m,emu_board_find(argv[1]));CHECK(emu_rom_load(m,argv[2])==EMU_OK&&emu_sd_open(&m->vera.card,argv[3])==EMU_OK);m->uart.output=output;CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);wait_text(0,"A:\\>");while(m->uart.tx_busy||m->uart.tx_count)cycles(1000);CHECK(emu_snapshot_save(&r,&input,"shell.state")==EMU_OK);
    const char *names[]={"create","replace","refuse-overwrite","empty","damaged-frame","wrong-sequence","duplicate-data","abort-data","whole-file-crc","abort-commit","lost-done","oversized-file","host-disconnected","nested-path","readonly","disk-error","65535-bytes","sector-boundary","damaged-start","wrong-commit-crc","cancel-after-done"};
    for(unsigned i=0;i<sizeof names/sizeof names[0];++i)if(argc==4||atoi(argv[4])==-1||(unsigned)atoi(argv[4])==i||(atoi(argv[4])==-2&&(i==ABORT_DATA||i==ABORT_COMMIT||i==LOST_DONE||i==CANCEL_DONE)))scenario(i,names[i]);
    CHECK(!remove("shell.state"));emu_runner_destroy(&r);emu_machine_destroy(m);free(m);return 0;
}
