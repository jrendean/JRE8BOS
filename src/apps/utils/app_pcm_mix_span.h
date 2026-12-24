#ifndef APP_PCM_MIX_SPAN_H
#define APP_PCM_MIX_SPAN_H
/* Private kernel boundary. No OS calls/bank mapping inside a span. Pointers are
 * flat RAM; remaining is positive. gain_shift 1..6 selects signed scaling;
 * otherwise a null level mutes without stopping phase. Native table layout
 * follows mixer policy: 6502 uses 128 entries and nonzero negative-sample bias;
 * Z80 uses 256 signed entries and zero bias. C supports both for reference.
 * Stop after the first Q8 cache wrap, including
 * a wrap on the final output. Advance output/phase/remaining; set wrapped.
 * The shared C caller refills between spans. Nonreentrant, as is the mixer.
 * Native kernels patch a private branch operand in writable app RAM once per
 * shifted span. ROM-only consumers must select the portable C backend. */
typedef struct {
    unsigned char* cache;
    const signed char* level;
    unsigned char* output;
    unsigned int phase,step;
    unsigned char remaining,wrapped,bias,gain_shift;
} app_pcm_mix_span_work;
extern app_pcm_mix_span_work app_pcm_mix_work;
void app_pcm_mix_span(void);
#ifdef APP_PCM_SPAN_REFERENCE
void app_pcm_mix_span_reference(void);
#endif
#if defined(__CC65__) || defined(_Z80)
#include <stddef.h>
typedef char app_pcm_span_layout[(sizeof(app_pcm_mix_span_work)==14 &&
    offsetof(app_pcm_mix_span_work,cache)==0 && offsetof(app_pcm_mix_span_work,level)==2 &&
    offsetof(app_pcm_mix_span_work,output)==4 && offsetof(app_pcm_mix_span_work,phase)==6 &&
    offsetof(app_pcm_mix_span_work,step)==8 && offsetof(app_pcm_mix_span_work,remaining)==10 &&
    offsetof(app_pcm_mix_span_work,wrapped)==11 && offsetof(app_pcm_mix_span_work,bias)==12 &&
    offsetof(app_pcm_mix_span_work,gain_shift)==13)?1:-1];
#endif
#endif
