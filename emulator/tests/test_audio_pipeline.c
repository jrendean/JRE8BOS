#include "jre8emu/audio.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while(0)
typedef struct { unsigned count; int16_t left,right; } capture;
static void output(void *context,int16_t left,int16_t right)
{ capture *c=context; ++c->count; c->left=left; c->right=right; }
static int16_t bits16(long long value) { return (int16_t)(value<0?-((-value+255)/256):value/256); }
int main(int argc,char **argv)
{
    emu_audio a; emu_audio_pipeline *p=&a.pipe; long long row[46]; unsigned lines=0; capture c={0};
    FILE *file; CHECK(argc==2); file=fopen(argv[1],"r"); CHECK(file); emu_audio_init(&a,0); a.output=output; a.output_context=&c;
    while(fscanf(file,"%lld",&row[0])==1) {
        for(unsigned i=1;i<46;++i) CHECK(fscanf(file,"%lld",&row[i])==1);
        CHECK(row[0]==lines+1);
        if(row[1]) emu_audio_attr(&a,(unsigned)row[2],(uint8_t)row[3]);
        if(row[4]) emu_audio_control(&a,(uint8_t)row[5]);
        if(row[6]) a.rate=(uint8_t)row[7];
        if(row[8]) emu_audio_write(&a,(uint8_t)row[9]);
        CHECK(emu_audio_advance(&a,(emu_tick)row[0]*40)==EMU_OK);
        const long long actual[]={a.lfsr,p->noise_shift,p->state,p->channel,p->byte,p->attr,p->attr_read,p->read_phase,p->read_noise,
            p->work_write,p->work_index,a.phase[0],a.noise[0],a.phase[15],a.noise[15],p->accum_left,p->accum_right,p->left,p->right,
            p->pcm_state,p->pcm_sample_left,p->pcm_sample_right,a.pcm_left,a.pcm_right,p->scaled_left,p->scaled_right,
            a.rate_phase,p->rate_bit,p->trigger,a.head,a.count,p->pcm_read,p->dac_left,p->dac_right,(long long)a.samples,!a.count};
        for(unsigned i=0;i<36;++i) if(actual[i]!=row[10+i]) {
            fprintf(stderr,"Audio clock %lld column %u: got %lld expected %lld\n",row[0],10+i,actual[i],row[10+i]); return 1;
        }
        CHECK(c.count==a.samples && c.left==bits16(row[42]) && c.right==bits16(row[43])); ++lines;
    }
    CHECK(!ferror(file) && !fclose(file) && lines==4096);
    puts("PASS: 4096 independent RTL clocks, PSG/PCM/FIFO/BRAM/noise/DAC state and signed output quantization"); return 0;
}
