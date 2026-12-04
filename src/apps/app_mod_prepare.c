#include "app_mod.h"
/* Initialized DATA keeps the scratch outside small Z80 BSS. Source/target are
 * logical bank-object offsets; the callbacks provide safe flat transfers. */
static unsigned char scratch[128]={1};
unsigned char app_mod_prepare(app_mod_song* s,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int),
    unsigned char (*write)(unsigned long,const unsigned char*,unsigned int),
    unsigned char (*cancel)(void)) {
    unsigned char c,i,j,n;unsigned int at,limit,loop_end;int value;
    app_mod_sample* sample;
    if(s->sample_shift || !read || !write) return 0;
    for(c=0;c<31;++c) {
        sample=&s->sample[c];limit=sample->length&0xFFFC;at=0;
        while(at<limit) {
            if(cancel && cancel()) return 0;
            n=limit-at>128?128:(unsigned char)(limit-at);
            if(!read((unsigned long)sample->source+at,scratch,n)) return 0;
            for(i=0;i<n/4;++i) {
                value=0;for(j=0;j<4;++j) value+=(signed char)scratch[i*4+j];
                scratch[i]=(unsigned char)(value/4);
            }
            if(!write((unsigned long)sample->source+at/4,scratch,n/4)) return 0;
            at+=n;
        }
        loop_end=(sample->loop_start+sample->loop_length)/4;
        sample->length=limit/4;sample->loop_start/=4;
        sample->loop_length=loop_end-sample->loop_start;
        if(sample->loop_length<2) sample->loop_start=sample->loop_length=0;
    }
    s->sample_shift=2;s->pitch_factor/=4;return 1;
}
