#include "jre8emu/fx.h"
#include "jre8emu/state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x);exit(1); } } while(0)
static const char *names[]={"address0","address1","high0","high1","data0","data1","control","tile","map","math",
    "index","hop","x","y","dx","dy","dx32","dy32","cache","accumulator","reset_sum","add_sum","poke","use_tile",
    "calc_position","calc_tile","overflow","fetch","fetch_port","save","save_port","ib_address","ib_flags","ib_value",
    "ib_write","ib_access","mac_output","cache8","fill_low","fill_high","ram_data","ram_nibbles","ram_word","ram_write","ram_access"};
static uint32_t le32(const uint8_t *p) { return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static void check_state(const emu_fx *f,const uint32_t *expected,unsigned row,const emu_fx_inputs *input) {
    emu_fx_memory m; emu_fx_memory_output(f,&m);
    uint32_t actual[]={f->address[0],f->address[1],f->flags[0]|(f->address[0]>>16),f->flags[1]|(f->address[1]>>16),
        f->data[0],f->data[1],f->control,f->tile,f->map,f->math,f->index,f->hop_start,f->position[0],f->position[1],
        f->slope[0],f->slope[1],f->times32[0],f->times32[1],f->cache,f->accumulator,f->reset_sum,f->add_sum,f->poke,
        f->use_tile,f->calc_position,f->calc_tile,f->overflow,f->fetch,f->fetch_port,f->save,f->save_port,f->ib_address,
        f->ib_flags,f->ib_value,f->ib_write,f->ib_access,emu_fx_output(f),emu_fx_cache_byte(f),emu_fx_fill_low(f),emu_fx_fill_high(f),
        m.data,m.nibbles,m.word,m.write,m.access};
    _Static_assert(sizeof actual/sizeof actual[0]==45,"FX oracle column contract");
    CHECK(emu_fx_valid(f));
    for(unsigned i=0;i<45;++i) if(actual[i]!=expected[i]) {
        fprintf(stderr,"FX clock %u %s: expected %08X, actual %08X (read %u write %u reg %u DC %u value %u)\n",
            row,names[i],expected[i],actual[i],input->read,input->write,input->reg,input->dcsel,input->value); exit(1);
    }
}
static void roundtrip(const emu_fx *source,emu_fx *dest,bool invalid) {
    FILE *file=tmpfile(); CHECK(file);
    emu_fx copy=*source; if(invalid) copy.address[0]=0x20000;
    emu_state_stream write={0}; write.file=file; write.version=10; emu_sha256_init(&write.hash);
    emu_fx_state(&copy,&write); CHECK(!write.failed && !fflush(file) && !fseek(file,0,SEEK_SET));
    emu_fx_init(dest);
    emu_state_stream read={0}; read.file=file; read.reading=true; read.version=10; emu_sha256_init(&read.hash);
    emu_fx_state(dest,&read); CHECK(read.failed==invalid); CHECK(!fclose(file));
}
int main(int argc,char **argv) {
    CHECK(argc==2); FILE *file=fopen(argv[1],"rb"); CHECK(file);
    uint8_t bytes[53*4],header[8]; CHECK(fread(header,1,8,file)==8 && le32(header)==0x5846384a && le32(header+4)==1);
    emu_fx f,resume; emu_fx_init(&f); emu_fx_init(&resume); unsigned rows=0,snapshots=0;
    for(;;) {
        size_t size=fread(bytes,1,sizeof bytes,file); if(!size) { CHECK(feof(file)); break; }
        CHECK(size==sizeof bytes); uint32_t values[53];
        for(unsigned i=0;i<53;++i) values[i]=le32(bytes+i*4);
        CHECK(values[0]<=1 && values[1]<=1 && values[2]<=1 && values[3]<32 && values[4]<64 && values[5]<2 && values[6]<256 && values[7]<256);
        emu_fx_inputs input={0}; input.reset=values[0]!=0;input.read=values[1]!=0;input.write=values[2]!=0;
        input.reg=(uint8_t)values[3];input.dcsel=(uint8_t)values[4];input.addrsel=(uint8_t)values[5];input.value=(uint8_t)values[6];input.vram=(uint8_t)values[7];
        emu_fx_tick(&f,&input); emu_fx_tick(&resume,&input);
        check_state(&f,values+8,rows,&input); check_state(&resume,values+8,rows,&input);
        if(rows%17==0) { roundtrip(&f,&resume,false);check_state(&resume,values+8,rows,&input);++snapshots; }
        ++rows;
    }
    CHECK(!fclose(file) && rows>=3000); roundtrip(&f,&resume,true);
    printf("PASS: %u independent R48 FX clocks, all 45 state/bus outputs, %u active serialization continuations and invalid-state rejection\n",rows,snapshots);
    return 0;
}
