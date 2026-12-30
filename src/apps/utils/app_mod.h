#ifndef APP_MOD_H
#define APP_MOD_H
#include "app_pcm_mix.h"
#if defined(_Z80) && !defined(APP_MOD_COMPACT_CACHE)
#define APP_MOD_CACHE_ALIGNMENT 256
#else
#define APP_MOD_CACHE_ALIGNMENT 1
#endif
#define APP_MOD_RATE 8 /* 25 MHz * 8 / 65536 = 3051.7578125 samples/s. */
#ifndef APP_MOD_PREPARE_SHIFT
#define APP_MOD_PREPARE_SHIFT 2
#endif
#if APP_MOD_PREPARE_SHIFT < 0 || APP_MOD_PREPARE_SHIFT > 2
#error APP_MOD_PREPARE_SHIFT_must_be_0_1_or_2
#endif
typedef struct {
    unsigned long source;
    unsigned long tuned_factor;
    unsigned int length,loop_start,loop_length;
    unsigned char volume,finetune;
} app_mod_sample;
/* One channel's frequently accessed state. Power-of-two stride keeps index
 * arithmetic cheap on both compilers; the two reserved bytes are intentional. */
typedef struct {
    unsigned int target,period,rendered_period;
    unsigned char slide,vibrato,phase,selected,effect,parameter,offset,rendered_sample;
    unsigned char reserved[2];
} app_mod_channel;
#if defined(__CC65__) || defined(_Z80)
typedef char app_mod_channel_stride[(sizeof(app_mod_channel)==16)?1:-1];
#endif
typedef struct {
#ifdef _Z80
    unsigned char cache[4*APP_PCM_CACHE+APP_MOD_CACHE_ALIGNMENT-1];
#endif
    app_pcm_voice voice[4];
    app_mod_channel channel[4];
    /* One contiguous mutable region; restart retains the following metadata. */
    unsigned char order,row,tick,speed,tempo,ended,error,next_order,next_row;
    unsigned int tick_fraction;
    unsigned int tick_samples;
    unsigned char timing_tempo,tick_part,tick_remainder,remainder_phase;
    unsigned char delay,delayed;
    app_mod_sample sample[31];
    unsigned char orders[128];
    unsigned char length,sample_shift;
    unsigned long pitch_factor,tick_factor;
#ifndef _Z80
    unsigned char cache[4*APP_PCM_CACHE+APP_MOD_CACHE_ALIGNMENT-1];
#endif
} app_mod_song;
/* Bounded four-channel M.K. proof player. Reader must fill exactly count bytes.
 * Open validates all stored patterns/effects before any sound is started.
 * Effects: 0..4,9,A,B,C,D,F and EA/EB/EE; unsupported features fail explicitly.
 * Sample lengths fit 16 bits; file positions/sizes are 32-bit. No heap.
 * Open/tick share decoding scratch and must not be entered recursively. */
unsigned char app_mod_open(app_mod_song* song,unsigned long size,unsigned char rate,
    unsigned char (*read)(unsigned long,unsigned char*,unsigned int));
/* Rewind an opened/prepared song without rereading or preparing samples again.
 * Retains sample metadata, source ownership and the four cache addresses. */
void app_mod_restart(app_mod_song* song);
/* Shift 0 keeps the original source bytes and pitch. Shifts 1 and 2 use
 * lossy preparation of the private RAM copy, never the original file:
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
