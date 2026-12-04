#ifndef APP_MOD_H
#define APP_MOD_H
#include "app_pcm_mix.h"
#define APP_MOD_RATE 8 /* 25 MHz * 8 / 65536 = 3051.7578125 samples/s. */
#ifndef APP_MOD_PREPARE_SHIFT
#define APP_MOD_PREPARE_SHIFT 2
#endif
#if APP_MOD_PREPARE_SHIFT != 1 && APP_MOD_PREPARE_SHIFT != 2
#error APP_MOD_PREPARE_SHIFT_must_be_1_or_2
#endif
typedef struct {
    unsigned long source;
    unsigned long tuned_factor;
    unsigned int length,loop_start,loop_length;
    unsigned char volume,finetune;
} app_mod_sample;
typedef struct {
    unsigned int target;
    unsigned char slide,vibrato,phase;
} app_mod_channel_fx;
typedef struct {
    app_pcm_voice voice[4];
    app_mod_sample sample[31];
    unsigned char orders[128],selected[4],effect[4],parameter[4],offset[4];
    unsigned int period[4];
    app_mod_channel_fx fx[4];
    unsigned char order,row,tick,speed,tempo,length,ended,error,next_order,next_row;
    unsigned int tick_fraction;
    unsigned long pitch_factor,tick_factor;
    unsigned int tick_samples;
    unsigned char timing_tempo,tick_part,tick_remainder,remainder_phase;
    unsigned char sample_shift,delay,delayed;
} app_mod_song;
/* Bounded four-channel M.K. proof player. Reader must fill exactly count bytes.
 * Open validates all stored patterns/effects before any sound is started.
 * Effects: 0..4,9,A,B,C,D,F and EA/EB/EE; unsupported features fail explicitly.
 * Sample lengths fit 16 bits; file positions/sizes are 32-bit. No heap. */
unsigned char app_mod_open(app_mod_song* song,unsigned long size,unsigned char rate,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int));
/* Low-fidelity preparation of the private RAM copy, never the original file:
 * box-average groups of two/four sample bytes, pack source offsets, correct pitch and
 * sample-offset commands. Must run before the first tracker tick; borrows the
 * unused voice-zero cache as scratch. Bounded chunks allow cancellation. */
unsigned char app_mod_prepare(app_mod_song* song,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int),
    unsigned char (*write)(unsigned long,const unsigned char*,unsigned int),
    unsigned char (*cancel)(void));
/* Return next tracker tick length in output samples, or zero on end/error.
 * Rendering/mixing must consume that many samples before requesting a new tick. */
unsigned int app_mod_tick(app_mod_song* song,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int));
/* Engine-private tick effects. Zero means no pitch update; otherwise return
 * the transient render period while retaining the unmodulated base period. */
unsigned int app_mod_fx_tick(app_mod_song* song,unsigned char channel);
#endif
