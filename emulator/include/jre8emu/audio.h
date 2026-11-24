#ifndef JRE8EMU_AUDIO_H
#define JRE8EMU_AUDIO_H
#include "scheduler.h"
typedef void (*emu_audio_output)(void *context,int16_t left,int16_t right);
typedef struct {
    emu_tick next;
    uint32_t phase[16];
    uint16_t noise[16],lfsr,jump[16];
    uint8_t fifo[4096],control,rate,rate_phase;
    unsigned head,count;
    int32_t pcm_left,pcm_right;
    uint64_t samples;
    emu_audio_output output;
    void *output_context;
} emu_audio;
void emu_audio_init(emu_audio *audio,emu_tick now);
emu_result emu_audio_advance(emu_audio *audio,emu_tick until,const uint8_t *psg);
uint8_t emu_audio_status(const emu_audio *audio);
void emu_audio_control(emu_audio *audio,uint8_t value);
void emu_audio_write(emu_audio *audio,uint8_t value);
#endif
