#include "app_mod.h"
#include <string.h>
/* PAL sample clock, nearest-neighbor Q8 stepping at the fixed PCM rate.
 * This is a deliberately bounded first player, not an Amiga hardware emulator. */
static const unsigned int semitone[16]={4096,4340,4598,4871,5161,5468,5793,6137,6502,6889,7298,7732,8192,8679,9195,9742};
static const unsigned int fine[16]={4096,4126,4156,4186,4216,4247,4277,4308,3866,3894,3923,3951,3980,4008,4037,4067};
static unsigned int word(const unsigned char* p) {return (unsigned int)p[0]*256+p[1];}
static unsigned char supported(unsigned char effect) {
    return effect<=2 || effect==9 || effect==10 || effect==11 || effect==12 || effect==13 || effect==15;
}
unsigned char app_mod_open(app_mod_song* s,unsigned long size,unsigned char rate,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char data[16],i,max_pattern=0,pattern,row,c,instrument,e;
    unsigned int n,at;unsigned long source;
    app_mod_sample* sample;
    memset(s,0,sizeof *s);s->speed=6;s->tempo=125;
    s->error=1; /* Cleared only after full preflight. */
    if(!rate || rate>128) return 0;
    s->pitch_factor=(2380278UL+(rate>>1))/rate;
    s->tick_factor=(1953125UL*rate+4)/8;
    if(size<1084 || !read(1080,data,4) || memcmp(data,"M.K.",4)) return 0;
    if(!read(950,data,2) || !data[0] || data[0]>128) return 0;
    s->length=data[0];if(!read(952,s->orders,128)) return 0;
    for(i=0;i<128;++i) {if(s->orders[i]>127) return 0;if(s->orders[i]>max_pattern) max_pattern=s->orders[i];}
    source=1084UL+((unsigned long)max_pattern+1)*1024;
    if(source>size) return 0;
    for(i=0;i<31;++i) {
        if(!read(42UL+(unsigned int)i*30,data,8)) return 0;
        sample=&s->sample[i];n=word(data);
        if(n>32767 || data[2]>15 || data[3]>64) return 0;
        sample->source=source;sample->length=n*2;
        sample->finetune=data[2];sample->volume=data[3];
        if(word(data+4)>32767 || word(data+6)>32767) return 0;
        sample->loop_start=word(data+4)*2;sample->loop_length=word(data+6)*2;
        if(sample->loop_length>2) {
            if(sample->loop_start>sample->length || sample->loop_length>sample->length-sample->loop_start) return 0;
        } else sample->loop_start=sample->loop_length=0;
        source+=sample->length;if(source>size) return 0;
    }
    /* Tolerate bounded trailers (the local corpus has nine extra bytes).
     * Never interpret trailers as sample payload. */
    if((unsigned long)size-source>256) return 0;
    for(pattern=0;pattern<=max_pattern;++pattern) for(row=0;row<64;++row) {
        if(!read(1084UL+(unsigned long)pattern*1024+(unsigned int)row*16,data,16)) return 0;
        for(c=0;c<4;++c) {
            at=(unsigned int)c*4;instrument=(data[at]&0xF0)|(data[at+2]>>4);
            n=((unsigned int)(data[at]&15)<<8)|data[at+1];e=data[at+2]&15;
            if(instrument>31 || (n && n<28) || !supported(e)) return 0;
            if(e==13 && ((data[at+3]&15)>9 || (data[at+3]>>4)*10+(data[at+3]&15)>63)) return 0;
        }
    }
    s->error=0;return 1;
}
static void pitch(app_mod_song* s,unsigned char c,unsigned char arpeggio) {
    unsigned long period;unsigned char instrument=s->selected[c];
    if(!instrument || !s->period[c]) return;
    period=s->period[c];
    if(s->sample[instrument-1].finetune)
        period=period*4096/fine[s->sample[instrument-1].finetune];
    if(arpeggio) period=period*4096/semitone[arpeggio];
    if(!period) period=1;
    /* Nearest Q8 step avoids the systematic flat pitch from truncation. */
    period=(s->pitch_factor+((unsigned int)period>>1))/period;if(period>65535UL) period=65535UL;
    s->voice[c].step=(unsigned int)period;
}
static unsigned char row(app_mod_song* s,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char data[16],c,at,instrument,e,p,reset_pitch,jumped=0,broken=0,jump_order=0,break_row=0;unsigned int period;
    app_pcm_voice* v;app_mod_sample* sample;
    if(s->order>=s->length) {s->ended=1;return 0;}
    if(!read(1084UL+(unsigned long)s->orders[s->order]*1024+(unsigned int)s->row*16,data,16)) {s->error=1;return 0;}
    s->next_order=s->order;s->next_row=s->row+1;
    if(s->next_row==64) {s->next_row=0;++s->next_order;}
    for(c=0;c<4;++c) {
        at=c*4;instrument=(data[at]&0xF0)|(data[at+2]>>4);
        period=((unsigned int)(data[at]&15)<<8)|data[at+1];
        e=data[at+2]&15;p=data[at+3];v=&s->voice[c];
        /* A preceding arpeggio may leave the last tick above the base note.
         * Otherwise the last computed step already matches an unchanged note. */
        reset_pitch=(unsigned char)(s->effect[c]==0 && s->parameter[c]!=0);
        s->effect[c]=e;s->parameter[c]=p;
        if(instrument) {s->selected[c]=instrument;v->volume=s->sample[instrument-1].volume;}
        if(e==9 && p) s->offset[c]=p;
        if(period && s->selected[c]) {
            s->period[c]=period;sample=&s->sample[s->selected[c]-1];
            v->source=sample->source;v->end=sample->length;
            v->position=e==9?((unsigned int)s->offset[c]<<8)>>s->sample_shift:0;
            v->loop_start=sample->loop_start;v->loop_length=sample->loop_length;
            v->phase=v->cache_count=0;v->active=(unsigned char)(v->position<v->end);
        }
        if(e==12) v->volume=p>64?64:p;
        if(e==15) {if(!p) s->ended=1;else if(p<32) s->speed=p;else s->tempo=p;}
        if(e==11) {jumped=1;jump_order=p;}
        if(e==13) {broken=1;break_row=(p>>4)*10+(p&15);}
        if(instrument || period || reset_pitch) pitch(s,c,0);
    }
    if(jumped) {s->next_order=jump_order;s->next_row=0;}
    if(broken) {s->next_order=jumped?jump_order:s->order+1;s->next_row=break_row;}
    return (unsigned char)!s->ended;
}
unsigned int app_mod_tick(app_mod_song* s,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char c,e,p,a;unsigned int n,f;
    app_pcm_voice* v;unsigned long duration;
    if(s->ended || s->error) return 0;
    if(!s->tick) {if(!row(s,read)) return 0;}
    else for(c=0;c<4;++c) {
        e=s->effect[c];p=s->parameter[c];v=&s->voice[c];a=0;
        if(e==1) s->period[c]=s->period[c]>p+28?s->period[c]-p:28;
        if(e==2) {s->period[c]+=p;if(s->period[c]>4095) s->period[c]=4095;}
        if(e==10) {
            if(p&0xF0) {n=v->volume+(p>>4);v->volume=n>64?64:(unsigned char)n;}
            else v->volume=v->volume>(p&15)?v->volume-(p&15):0;
        }
        if(e==0 && p) {a=s->tick%3;if(a) a=a==1?p>>4:p&15;}
        if((e==0 || e==1 || e==2) && p) pitch(s,c,a);
    }
    /* Q8 tracker tick length from the actual selected VERA rate, not CPU or
     * VSYNC timing. Carry fractional samples across tempo changes. */
    if(s->timing_tempo!=s->tempo) {
        duration=s->tick_factor/s->tempo;
        s->tick_samples=(unsigned int)(duration>>8);s->tick_part=(unsigned char)duration;
        s->tick_remainder=(unsigned char)(s->tick_factor-duration*s->tempo);
        s->remainder_phase=0;s->timing_tempo=s->tempo;
    }
    f=(unsigned int)s->tick_remainder+s->remainder_phase;n=0;
    if(f>=s->tempo) {f-=s->tempo;n=1;}
    s->remainder_phase=(unsigned char)f;
    f=s->tick_part+s->tick_fraction+n;
    s->tick_fraction=f&255;n=s->tick_samples+(f>>8);
    if(++s->tick>=s->speed) {s->tick=0;s->order=s->next_order;s->row=s->next_row;}
    return n;
}
