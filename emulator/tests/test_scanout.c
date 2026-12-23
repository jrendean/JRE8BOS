#include "jre8emu/vera.h"
#include <stdlib.h>
#include <stdio.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1); } } while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2); FILE *f=fopen(argv[1],"r"); CHECK(f);
    emu_vera *v=malloc(sizeof *v); CHECK(v);
    for(unsigned c=0;c<4;++c) {
        emu_vera_init(v); emu_scanout *p=&v->scanout;
        v->composer[0][0]=0x71; v->composer[0][3]=0x3c;
        v->composer[0][1]=(uint8_t)(c==0?128:c==1?64:c==2?255:129);
        v->composer[0][2]=(uint8_t)(c==2?255:128);
        v->composer[1][0]=(uint8_t)(c==1?3:0); v->composer[1][1]=(uint8_t)(c==2?150:160);
        v->composer[1][2]=(uint8_t)(c==1?1:0);
        if(c==3) { v->raster_line=523; v->composer_line=523; v->composer_previous=522; }
        for(unsigned i=0;i<256;++i) {
            unsigned rgb=((i&15)<<8)|((i>>4)<<4)|((i&15)^(i>>4));
            v->vram[0x1fa00+i*2]=(uint8_t)rgb; v->vram[0x1fa01+i*2]=(uint8_t)(rgb>>8);
        }
        for(unsigned i=0;i<1024;++i) for(unsigned b=0;b<2;++b) {
            unsigned index=i<512?i:(b*256+(i&255));
            p->layers[0][b][i]=(uint8_t)(index+(i<512?b:2));
            p->layers[1][b][i]=(uint8_t)(index%3==0?index+(i<512?b+7:9):0);
            unsigned n=i&3;
            p->sprites[b][i]=(uint16_t)(n==3?0:0x3000+((n+1+b*3)<<8)+(n+1+b*3));
        }
        for(unsigned k=0;k<2400;++k) {
            unsigned expected[19];
            for(unsigned n=0;n<19;++n) CHECK(fscanf(f,n==18?"%u":"%u,",&expected[n])==1);
            CHECK(expected[0]==c && expected[1]==k);
            for(unsigned i=0;i<2;++i) {
                p->engine.layer[i].write=true; p->engine.layer[i].write_index=(uint16_t)(k*3%1024);
                p->engine.layer[i].write_data=(uint8_t)(i?(k%5==0?k*11:0):k*7);
            }
            unsigned ox=p->coord_x[1],oy=p->coord_y[1];
            CHECK(emu_vera_advance(v,(k+1)*40)==EMU_OK);
            unsigned output=ox<640 && oy<480?p->frame[oy*640+ox]:0;
            unsigned actual[]={c,k,p->x,v->raster_line,p->scaled_x,p->scaled_y,p->start,p->vertical,p->active,
                p->bank,p->layer_read[0],p->layer_read[1],p->sprite_read,p->palette,output,p->erase_index,p->erase,
                v->composer_line,v->composer_previous};
            for(unsigned n=0;n<19;++n) if(actual[n]!=expected[n]) {
                fprintf(stderr,"case %u clock %u column %u: C=%u RTL=%u\n",c,k,n,actual[n],expected[n]); return 1;
            }
        }
        emu_sd_close(&v->card);
    }
    unsigned extra; CHECK(fscanf(f," %u",&extra)==EOF); CHECK(!fclose(f)); free(v);
    puts("PASS: 9600 RTL composer, line-buffer and VGA clocks"); return 0;
}
