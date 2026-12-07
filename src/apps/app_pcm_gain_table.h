/* Shared compile-time gain definitions: portable mixer reference and the
 * separately checked auxiliary table module use exactly this source. */
#include "app_pcm_gain_shape.h"
#ifdef _Z80
#define LEVEL_BYTES 256
#else
#define LEVEL_BYTES 128
#endif
#define GAIN_DIVISOR (1<<(7-APP_PCM_CHANNELS))
#define SIGNED_BYTE(n) ((n)<128?(n):(n)-256)
/* Explicit floor division, including negative bytes, folded by the compiler. */
#define GAIN_VALUE(v,n) ((signed char)((SIGNED_BYTE(n)*(v)-(SIGNED_BYTE(n)<0?GAIN_DIVISOR-1:0))/GAIN_DIVISOR))
#define GAIN8(v,n) GAIN_VALUE(v,n),GAIN_VALUE(v,(n)+1),GAIN_VALUE(v,(n)+2),GAIN_VALUE(v,(n)+3),GAIN_VALUE(v,(n)+4),GAIN_VALUE(v,(n)+5),GAIN_VALUE(v,(n)+6),GAIN_VALUE(v,(n)+7)
#define GAIN32(v,n) GAIN8(v,n),GAIN8(v,(n)+8),GAIN8(v,(n)+16),GAIN8(v,(n)+24)
#define GAIN128(v,n) GAIN32(v,n),GAIN32(v,(n)+32),GAIN32(v,(n)+64),GAIN32(v,(n)+96)
#ifdef _Z80
#define GAIN_ROW(v) {GAIN128(v,0),GAIN128(v,128)},
#else
#define GAIN_ROW(v) {GAIN128(v,0)},
#endif
#ifdef _Z80
#pragma constseg rodata_pcm_levels
#elif defined(APP_PCM_GAIN_MODULE)
#pragma rodata-name(push,"PCMGAIN")
#endif
#ifdef APP_PCM_GAIN_MODULE
const signed char levels[11][LEVEL_BYTES]={NONPOWER_GAINS(GAIN_ROW)};
#else
static const signed char levels[11][LEVEL_BYTES]={NONPOWER_GAINS(GAIN_ROW)};
#endif
#ifdef _Z80
#pragma constseg rodata_compiler
#elif defined(APP_PCM_GAIN_MODULE)
#pragma rodata-name(pop)
#endif
