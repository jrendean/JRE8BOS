#include "app_mod.h"
#ifdef __CC65__
#pragma register-vars(push,on)
#endif
#include <string.h>
#include <stddef.h>
/* Validation and tick decoding never overlap. Share their small read buffer
 * instead of indexing a software-stack array in every channel decode. These
 * entry points are nonreentrant, like the PCM producer they feed. */
static unsigned char data[16];
void app_mod_restart(app_mod_song* s) {
    unsigned char c;
    register app_pcm_voice* v=s->voice;
    unsigned char* cache=s->cache;
#if APP_MOD_CACHE_ALIGNMENT == 256
    cache=(unsigned char*)(((unsigned int)cache+255)&0xFF00U);
#endif
    /* Cache bytes and prepared samples are outside this mutable prefix. */
    memset(s->voice,0,offsetof(app_mod_song,sample)-offsetof(app_mod_song,voice));
    for(c=0;c<4;++c,++v) {v->cache=cache;cache+=APP_PCM_CACHE;}
    s->speed=6;s->tempo=125;
}
/* PAL sample clock, nearest-neighbor Q8 stepping at the fixed PCM rate.
 * This is a deliberately bounded first player, not an Amiga hardware emulator. */
static const unsigned int semitone[16]={4096,4340,4598,4871,5161,5468,5793,6137,6502,6889,7298,7732,8192,8679,9195,9742};
static const unsigned char fine_delta[16]={0,30,60,90,120,151,181,212,230,202,173,145,116,88,59,29};
/* The Q12 correction is at most 230/4096. Its product fits even at rate 1;
 * negative corrections use the opposite tie rule to round the final factor. */
static unsigned long tuned(unsigned long factor,unsigned char fine) {
    unsigned long delta=factor*fine_delta[fine]+2047;
    if(fine<8) ++delta;
    delta>>=12;return fine<8?factor+delta:factor-delta;
}
static unsigned int word(const unsigned char* p) {return (unsigned int)p[0]*256+p[1];}
static unsigned char supported(unsigned char effect,unsigned char parameter) {
    if(effect==14) return (parameter&224)==160 || (parameter&240)==224;
    return effect<=4 || effect>=9; /* The caller supplies a masked four-bit effect. */
}
unsigned char app_mod_open(register app_mod_song* s,unsigned long size,unsigned char rate,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char i,max_pattern=0,pattern,row,c,instrument,e;
    unsigned int n,at;unsigned long source;
    app_mod_sample* sample;
    /* Restart clears all mutable state. Successful preflight writes every
     * sample/order field; caches are filled only after cache_valid is reset.
     * Avoid clearing a kilobyte of unused cache data on each open. */
    app_mod_restart(s);s->sample_shift=0;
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
        sample->tuned_factor=tuned(s->pitch_factor,sample->finetune);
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
            if(instrument>31 || (n && n<28) || !supported(e,data[at+3])) return 0;
            if(e==13 && ((data[at+3]&15)>9 || (data[at+3]>>4)*10+(data[at+3]&15)>63)) return 0;
        }
    }
    s->error=0;return 1;
}
static void pitch(register app_mod_song* s,unsigned char c,unsigned int base,unsigned char arpeggio) {
    register app_mod_channel* f=&s->channel[c];
    unsigned int period=base;unsigned long numerator;unsigned char instrument=f->selected;
    if(!instrument || !base) return;
    if(arpeggio) period=(unsigned long)period*4096/semitone[arpeggio];
    if(!period) period=1;
    if(f->rendered_period==period && f->rendered_sample==instrument) return;
    f->rendered_period=period;f->rendered_sample=instrument;
    /* Nearest Q8 step avoids the systematic flat pitch from truncation. */
    numerator=s->sample[instrument-1].tuned_factor+(period>>1);
    if(numerator<65536UL) s->voice[c].step=(unsigned int)numerator/period;
    else {numerator/=period;s->voice[c].step=numerator>65535UL?65535U:(unsigned int)numerator;}
}
static unsigned char row(register app_mod_song* s,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char c,at,instrument,e,p,reset_pitch,jumped=0,broken=0,jump_order=0,break_row=0;unsigned int period;
    register app_pcm_voice* v;app_mod_sample* sample;register app_mod_channel* fx;
    if(s->order>=s->length) {s->ended=1;return 0;}
    if(!read(1084UL+(unsigned long)s->orders[s->order]*1024+(unsigned int)s->row*16,data,16)) {s->error=1;return 0;}
    s->next_order=s->order;s->next_row=s->row+1;
    if(s->next_row==64) {s->next_row=0;++s->next_order;}
    for(c=0;c<4;++c) {
        at=c*4;instrument=(data[at]&0xF0)|(data[at+2]>>4);
        period=((unsigned int)(data[at]&15)<<8)|data[at+1];
        e=data[at+2]&15;p=data[at+3];v=&s->voice[c];fx=&s->channel[c];
        /* A preceding arpeggio may leave the last tick above the base note.
         * Otherwise the last computed step already matches an unchanged note. */
        reset_pitch=(unsigned char)((fx->effect==0 && fx->parameter!=0) || fx->effect==4);
        fx->effect=e;fx->parameter=p;
        if(instrument) {fx->selected=instrument;v->volume=s->sample[instrument-1].volume;}
        if(e==3) {
            if(p) fx->slide=p;
            if(period) fx->target=period;
            period=0; /* A target note never retriggers the playing sample. */
        }
        if(e==4) {
            if(p&15) fx->vibrato=(fx->vibrato&240)|(p&15);
            if(p&240) fx->vibrato=(fx->vibrato&15)|(p&240);
        }
        if(e==9 && p) fx->offset=p;
        if(period && fx->selected) {
            fx->period=period;sample=&s->sample[fx->selected-1];
            v->source=sample->source;v->end=sample->length;
            v->position=e==9?((unsigned int)fx->offset<<8)>>s->sample_shift:0;
            v->loop_start=sample->loop_start;v->loop_length=sample->loop_length;
            v->phase=0;v->cache_valid=0;v->active=(unsigned char)(v->position<v->end);
            fx->phase=0;
        }
        if(e==12) v->volume=p>64?64:p;
        if(e==15) {if(!p) s->ended=1;else if(p<32) s->speed=p;else s->tempo=p;}
        if(e==11) {jumped=1;jump_order=p;}
        if(e==13) {broken=1;break_row=(p>>4)*10+(p&15);}
        if(e==14 && (p>>4)==14) s->delay=p&15;
        if(instrument || period || reset_pitch) pitch(s,c,fx->period,0);
    }
    if(jumped) {s->next_order=jump_order;s->next_row=0;}
    if(broken) {s->next_order=jumped?jump_order:s->order+1;s->next_row=break_row;}
    return (unsigned char)!s->ended;
}
unsigned int app_mod_tick(register app_mod_song* s,unsigned char (*read)(unsigned long,unsigned char*,unsigned int)) {
    unsigned char c,e,p,a;unsigned int n,f,period;
    register app_mod_channel* channel;
    unsigned long duration;
    if(s->ended || s->error) return 0;
    if(!s->tick && !s->delayed) {if(!row(s,read)) return 0;}
    for(c=0;c<4;++c) {
        channel=&s->channel[c];e=channel->effect;p=channel->parameter;a=0;
        if(!e && !p) continue;
        if(e>4 && e!=10 && e!=14) continue;
        if(!s->tick && !s->delayed && e!=14) continue;
        period=app_mod_fx_tick(s,c);
        if(e==0 && p && (s->tick || s->delayed)) {
            a=s->tick%3;if(a) a=a==1?p>>4:p&15;
            period=channel->period;
        }
        if(period) pitch(s,c,period,a);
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
    if(++s->tick>=s->speed) {
        s->tick=0;
        if(s->delay) {--s->delay;s->delayed=1;}
        else {s->delayed=0;s->order=s->next_order;s->row=s->next_row;}
    }
    return n;
}

#ifdef __CC65__
#pragma register-vars(pop)
#endif
