#ifndef APP_PCM_H
#define APP_PCM_H
/* Exclusive polled 8-bit mono FIFO session. Start only when PCM rate is zero;
 * PSG, video and IRQ enables are untouched. FIFO contents cannot be restored. */
unsigned char app_pcm_begin(unsigned char volume);
void app_pcm_rate(unsigned char rate);
unsigned char app_pcm_low(void);
unsigned char app_pcm_empty(void);
void app_pcm_stop(void);
/* Caller owns FIFO capacity: <=255 bytes when low (<1024 occupied) is safe. */
void app_platform_vera_pcm_write(const unsigned char* data,unsigned char count);
#endif
