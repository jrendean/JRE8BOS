#ifndef RC_AUDIO_H
#define RC_AUDIO_H
void rc_audio_init(void);
void rc_audio_stop(void);
void rc_audio_event(unsigned char event,unsigned char terminal);
extern unsigned char rc_muted;
#endif
