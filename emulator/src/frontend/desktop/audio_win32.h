#ifndef JRE8EMU_AUDIO_WIN32_H
#define JRE8EMU_AUDIO_WIN32_H
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdbool.h>
enum { HOST_AUDIO_BLOCK=960,HOST_AUDIO_BUFFERS=6,HOST_AUDIO_CAPACITY=8192 };
typedef struct {
    HWAVEOUT device;
    WAVEHDR headers[HOST_AUDIO_BUFFERS];
    int16_t blocks[HOST_AUDIO_BUFFERS][HOST_AUDIO_BLOCK*2];
    int16_t queue[HOST_AUDIO_CAPACITY][2];
    unsigned head,count,resample;
    uint64_t dropped;
    MMRESULT error;
    bool muted;
} win_audio;
void win_audio_open(win_audio *audio);
void win_audio_close(win_audio *audio);
void win_audio_clear(win_audio *audio);
void win_audio_sample(win_audio *audio,int16_t left,int16_t right,bool play);
void win_audio_pump(win_audio *audio);
#endif
