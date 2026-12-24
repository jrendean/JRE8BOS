#include "jre8emu/graphics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while(0)
static uint8_t ram[131072],attrs[1024],layers[2][1024],regs[2][7];
static uint16_t sprites[1024];
static void put(uint8_t *p,uint32_t v) { for(unsigned i=0;i<4;++i) p[i]=(uint8_t)(v>>(i*8)); }
static void setup(unsigned c,emu_graphics_inputs *in)
{
    memset(attrs,0,sizeof attrs); memset(layers,0,sizeof layers); memset(sprites,0,sizeof sprites);
    regs[0][0]=(uint8_t)((c%8)|(c>=8?8:0)|((c%4)<<4)|(((c/4)%4)<<6));
    regs[1][0]=(uint8_t)(((c+3)%8)|(c>=8?8:0)|(((c+1)%4)<<4)|(((c/4)%4)<<6));
    regs[0][1]=0x30; regs[1][1]=0x50; regs[0][2]=(uint8_t)(0x40|((c>>3)&1)|((c>>1)&2)); regs[1][2]=(uint8_t)(0x80|(c&3));
    regs[0][3]=(uint8_t)(c*11); regs[0][4]=(uint8_t)(c%4); regs[0][5]=(uint8_t)(c*7); regs[0][6]=(uint8_t)(c%3);
    regs[1][3]=(uint8_t)(c*9); regs[1][4]=(uint8_t)(c%3); regs[1][5]=(uint8_t)(c*13); regs[1][6]=(uint8_t)(c%4);
    for(unsigned i=0;i<32768;++i) put(ram+i*4,c==0?0x01010101u:((uint32_t)i*0x01234567u)^(0x89abcdefu+c*0x10101u));
    for(unsigned i=0;i<12;++i) {
        unsigned x=c==0?(i<8?700:(i-8)*50):i*7;
        uint32_t low=(0x80+i*32)|((c==0||i%2)?0x8000u:0)|(x<<16);
        uint32_t high=((c==0?1:i%3+1)<<18)|((1u<<(i%4))<<20)|((i%16)<<24)|((c==0?3:i%4)<<28);
        if(c) high|=((i&1)<<16)|((i&2)<<16)|(((c/2)%4)<<30);
        put(attrs+i*8,low); put(attrs+i*8+4,high);
    }
    memset(in,0,sizeof *in); in->vram=ram; in->attrs=attrs; in->regs[0]=regs[0]; in->regs[1]=regs[1];
    in->layers[0]=layers[0]; in->layers[1]=layers[1]; in->sprites=sprites; in->line=(c*3)&7;
    in->enabled[0]=c!=0&&c!=4; in->enabled[1]=c>=8||c==4;
}
int main(int argc,char **argv)
{
    FILE *trace,*buffers; long long row[51]; unsigned rows=0;
    CHECK(argc==3 || (argc==4 && !strcmp(argv[3],"r48"))); trace=fopen(argv[1],"r"); buffers=fopen(argv[2],"rb"); CHECK(trace&&buffers);
    for(unsigned c=0;c<16;++c) {
        emu_graphics_engine g={0}; emu_graphics_inputs in; setup(c,&in); in.r48=argc==4;
        for(unsigned clock=0;clock<800;++clock) {
            for(unsigned i=0;i<51;++i) CHECK(fscanf(trace,"%lld",&row[i])==1);
            CHECK(row[0]==c && row[1]==clock); in.cpu=row[2]!=0; in.cpu_addr=(unsigned)row[3];
            in.start=clock==0; in.frame_done=clock==799; emu_graphics_tick(&g,&in);
            emu_layer_engine *a=&g.layer[0],*b=&g.layer[1]; emu_sprite_engine *s=&g.sprite;
            unsigned packed_high=(((s->high>>28)&3)<<11)|(((s->high>>24)&15)<<7)|(((s->high>>20)&15)<<3)|
                (((s->high>>18)&3)<<1)|((s->high>>16)&1);
            const long long actual[]={g.ack[0],g.ack[1],g.ack[2],g.ram_data,
                a->state,a->bus_addr,a->strobe,a->htile,a->word,a->lb_index,b->state,b->bus_addr,b->strobe,b->htile,b->word,b->lb_index,
                s->find_state,s->sprite_index,s->state,s->xcnt,s->timer,s->bus_addr,s->strobe,s->low&0x03ff8fffu,packed_high,
                s->attr,s->render_data,s->index,s->dest,s->collisions,s->frame_collisions,
                a->render_data,a->render_map,a->xcnt,a->busy,a->render_start,a->write_index,a->write_data,a->write,
                b->render_data,b->render_map,b->xcnt,b->busy,b->render_start,b->write_index,b->write_data,b->write};
            for(unsigned i=0;i<47;++i) if(actual[i]!=row[i+4]) {
                fprintf(stderr,"Graphics case %u clock %u column %u: got %lld expected %lld\n",c,clock,i+4,actual[i],row[i+4]); return 1;
            }
            ++rows;
        }
        for(unsigned bank=0;bank<2;++bank) for(unsigned i=0;i<1024;++i) CHECK(fgetc(buffers)==layers[bank][i]);
        for(unsigned i=0;i<1024;++i) { unsigned lo=(unsigned)fgetc(buffers),hi=(unsigned)fgetc(buffers); CHECK(lo+(hi<<8)==sprites[i]); }
    }
    CHECK(rows==12800 && fscanf(trace," %lld",&row[0])==EOF && fgetc(buffers)==EOF && !fclose(trace) && !fclose(buffers));
    puts("PASS: 12800 pinned RTL graphics clocks, shared VRAM grants, layer/sprite states and complete line buffers"); return 0;
}
