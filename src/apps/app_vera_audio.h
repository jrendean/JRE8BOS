#ifndef APP_VERA_AUDIO_H
#define APP_VERA_AUDIO_H

/* Raw VERA frequency units; stereo route bits $40/$80. No audible-hardware
 * claim. Caller owns the selected channels and invokes cleanup on every exit. */
unsigned char app_vera_psg_set(unsigned char channel, unsigned int frequency,
    unsigned char volume, unsigned char waveform, unsigned char route);
void app_vera_psg_stop_all(void);

#endif
