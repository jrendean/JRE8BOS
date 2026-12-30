#ifndef APP_PCM_MIX_H
#define APP_PCM_MIX_H
#include "app_pcm.h"
#define APP_PCM_BLOCK 192
#define APP_PCM_CACHE 256
typedef struct {
    unsigned char* cache;
    unsigned long source;
    unsigned int position,end,loop_start,loop_length,step,phase;
    unsigned char volume,active,cache_valid;
} app_pcm_voice;
/* Signed 8-bit nearest-neighbor, four voices, volume 0..64 (17 levels); Q8 steps.
 * One producer, nonreentrant. Uses 1408-byte (6502) or 2816-byte (Z80) gain maps;
 * mute still
 * advances phase and source position.
 * position is the next source-cache fill offset, phase is Q8 within the cache.
 * Bind each active voice to its own caller-owned 256-byte flat cache before
 * mixing; compact metadata is independent of sample storage. No allocation.
 * cache_valid is 0 for stale data, 1 for a single span, 2 for a periodic cache.
 * Set phase/cache_valid to zero when triggering a note or sample offset.
 * Reader supplies immutable sample bytes, including bank/cache boundaries.
 * Count is 1..APP_PCM_BLOCK frames; output holds count*APP_PCM_CHANNELS bytes.
 * Stereo is planar L then R, voices 0/3 left and 1/2 right. Each stereo side
 * sums two voices at twice the mono gain, retaining signed 8-bit headroom.
 * Returns zero on invalid arguments or source failure. */
unsigned char app_pcm_mix(app_pcm_voice* voices,unsigned char* output,
    unsigned char count,unsigned char (*read)(unsigned long,unsigned char*,unsigned int));
#endif
