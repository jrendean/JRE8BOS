#ifndef APP_MOD_H
#define APP_MOD_H
#include "app_pcm_mix.h"
#define APP_MOD_RATE 8 /* 25 MHz * 8 / 65536 = 3051.7578125 samples/s. */
typedef struct {
    unsigned int source,length,loop_start,loop_length;
    unsigned char volume,finetune;
} app_mod_sample;
typedef struct {
    app_pcm_voice voice[4];
    app_mod_sample sample[31];
    unsigned char orders[128],selected[4],effect[4],parameter[4],offset[4];
    unsigned int period[4];
    unsigned char order,row,tick,speed,tempo,length,ended,error,next_order,next_row;
    unsigned int tick_fraction;
    unsigned long pitch_factor,tick_factor;
    unsigned int tick_samples;
    unsigned char timing_tempo,tick_part,tick_remainder,remainder_phase;
    unsigned char sample_shift;
} app_mod_song;
/* Bounded four-channel M.K. proof player. Reader must fill exactly count bytes.
 * Open validates all stored patterns/effects before any sound is started.
 * Supported effects: 0,1,2,9,A,B,C,D,F; unsupported features fail explicitly.
 * Sample lengths and total file size must fit 16 bits. No dynamic allocation. */
unsigned char app_mod_open(app_mod_song* song,unsigned int size,unsigned char rate,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int));
/* Low-fidelity preparation of the private RAM copy, never the original file:
 * box-average groups of four sample bytes, retain offsets, correct pitch and
 * sample-offset commands. Bounded chunks allow cooperative cancellation. */
unsigned char app_mod_prepare(app_mod_song* song,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int),
    unsigned char (*write)(unsigned long,const unsigned char*,unsigned int),
    unsigned char (*cancel)(void));
/* Return next tracker tick length in output samples, or zero on end/error.
 * Rendering/mixing must consume that many samples before requesting a new tick. */
unsigned int app_mod_tick(app_mod_song* song,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int));
#endif
