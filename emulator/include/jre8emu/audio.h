#ifndef JRE8EMU_AUDIO_H
#define JRE8EMU_AUDIO_H
#include "scheduler.h"
typedef void (*emu_audio_output)(void *context,int16_t left,int16_t right);
typedef struct {
    emu_tick clock,now;
    uint8_t attrs[64];
    uint32_t attr,read_phase;
    uint16_t noise_shift,read_noise;
    uint8_t state,channel,byte,attr_read,work_index;
    bool work_write;
    int32_t accum_left,accum_right,left,right;
    uint8_t pcm_state,pcm_read,rate_bit;
    uint16_t pcm_sample_left,pcm_sample_right;
    int32_t scaled_left,scaled_right,dac_left,dac_right;
    bool trigger;
    uint8_t attr_index,attr_value,write_value;
    bool attr_pending,write_pending,reset_pending;
} emu_audio_pipeline;
typedef struct {
    emu_tick next;
    uint32_t phase[16];
    uint16_t noise[16],lfsr,jump[16];
    uint8_t fifo[4096],control,rate,rate_phase;
    unsigned head,count;
    int32_t pcm_left,pcm_right;
    uint64_t samples;
    emu_audio_pipeline pipe;
    bool r48; /* Selected by the VERA profile, not an independent host option. */
    emu_audio_output output;
    void *output_context;
} emu_audio;
void emu_audio_init(emu_audio *audio,emu_tick now);
emu_result emu_audio_advance(emu_audio *audio,emu_tick until);
void emu_audio_attr(emu_audio *audio,unsigned index,uint8_t value);
emu_result emu_audio_legacy(emu_audio *audio,emu_tick now,const uint8_t *psg);
uint8_t emu_audio_status(const emu_audio *audio);
void emu_audio_control(emu_audio *audio,uint8_t value);
void emu_audio_write(emu_audio *audio,uint8_t value);
#endif
