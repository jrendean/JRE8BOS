#ifndef APP_PCM_H
#define APP_PCM_H
#ifndef APP_PCM_CHANNELS
#define APP_PCM_CHANNELS 1
#endif
#if APP_PCM_CHANNELS != 1 && APP_PCM_CHANNELS != 2
#error APP_PCM_CHANNELS_must_be_1_or_2
#endif
/* Exclusive polled 8-bit FIFO session, APP_PCM_CHANNELS selects mono/stereo
 * consistently across the app-linked producer. Start only when PCM rate is zero;
 * PSG, video and IRQ enables are untouched. FIFO contents cannot be restored. */
unsigned char app_pcm_begin(unsigned char volume);
/* Change master volume (0..15) without flushing FIFO or changing its clock. */
unsigned char app_pcm_volume(unsigned char volume);
void app_pcm_rate(unsigned char rate);
unsigned char app_pcm_low(void);
unsigned char app_pcm_empty(void);
void app_pcm_stop(void);
/* Caller owns FIFO capacity: <=255 bytes when low (<1024 occupied) is safe. */
void app_platform_vera_pcm_write(const unsigned char* data,unsigned char count);
/* Planar stereo: count left bytes followed by count right bytes. Writes
 * interleaved L,R frames; caller reserves 2*count FIFO bytes. */
void app_platform_vera_pcm_write_planar(const unsigned char* data,unsigned char count);
#endif
