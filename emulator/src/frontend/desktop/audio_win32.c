#include "audio_win32.h"
#include <string.h>
void win_audio_open(win_audio *a)
{
    WAVEFORMATEX format; unsigned i;
    memset(a,0,sizeof *a); memset(&format,0,sizeof format);
    format.wFormatTag=WAVE_FORMAT_PCM; format.nChannels=2;
    format.nSamplesPerSec=48000; format.wBitsPerSample=16;
    format.nBlockAlign=4; format.nAvgBytesPerSec=192000;
    a->error=waveOutOpen(&a->device,WAVE_MAPPER,&format,0,0,CALLBACK_NULL);
    if(a->error!=MMSYSERR_NOERROR) { a->device=NULL; return; }
    for(i=0;i<HOST_AUDIO_BUFFERS;++i) {
        a->headers[i].lpData=(LPSTR)a->blocks[i];
        a->headers[i].dwBufferLength=sizeof a->blocks[i];
        a->error=waveOutPrepareHeader(a->device,&a->headers[i],sizeof(WAVEHDR));
        if(a->error!=MMSYSERR_NOERROR) break;
    }
}
void win_audio_clear(win_audio *a)
{
    if(a->device) waveOutReset(a->device);
    a->head=a->count=0;
}
void win_audio_close(win_audio *a)
{
    unsigned i;
    if(!a->device) return;
    waveOutReset(a->device);
    for(i=0;i<HOST_AUDIO_BUFFERS;++i) if(a->headers[i].dwFlags&WHDR_PREPARED)
        waveOutUnprepareHeader(a->device,&a->headers[i],sizeof(WAVEHDR));
    waveOutClose(a->device); a->device=NULL;
}
void win_audio_sample(win_audio *a,int16_t left,int16_t right,bool play)
{
    unsigned tail;
    /* Nearest-neighbor conversion from exactly 25MHz/512 to 48kHz; no
     * host-clock feedback into device state. Filtering remains future work. */
    a->resample+=24576000;
    if(a->resample<25000000) return;
    a->resample-=25000000;
    if(!play || a->muted || !a->device || a->error!=MMSYSERR_NOERROR) return;
    if(a->count==HOST_AUDIO_CAPACITY) { ++a->dropped; return; }
    tail=(a->head+a->count)%HOST_AUDIO_CAPACITY;
    a->queue[tail][0]=left; a->queue[tail][1]=right; ++a->count;
}
void win_audio_pump(win_audio *a)
{
    unsigned i,j;
    if(!a->device || a->muted || a->error!=MMSYSERR_NOERROR) return;
    for(i=0;i<HOST_AUDIO_BUFFERS && a->count>=HOST_AUDIO_BLOCK;++i) {
        WAVEHDR *h=&a->headers[i];
        if(h->dwFlags&WHDR_INQUEUE) continue;
        for(j=0;j<HOST_AUDIO_BLOCK;++j) {
            a->blocks[i][j*2]=a->queue[a->head][0];
            a->blocks[i][j*2+1]=a->queue[a->head][1];
            a->head=(a->head+1)%HOST_AUDIO_CAPACITY; --a->count;
        }
        a->error=waveOutWrite(a->device,h,sizeof *h);
        if(a->error!=MMSYSERR_NOERROR) break;
    }
}
