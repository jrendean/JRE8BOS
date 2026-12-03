#ifndef APP_PSG_EFFECT_H
#define APP_PSG_EFFECT_H

/* Finite, caller-clocked sequence on one caller-owned PSG channel.
 * Durations and elapsed time use the same units (normally video frames).
 * Keep the step array alive and unchanged until completion/stop. No heap,
 * interrupts, frame waits or input polling; callers handle cancellation.
 * Initialize each state once before use; stop before discarding/reinitializing.
 * Separate states must own different channels. Do not mix direct SOUND writes
 * with an active effect on its channel. */
typedef struct {
    unsigned int frequency, duration;
    unsigned char volume, waveform, route;
} app_psg_step;
typedef struct {
    const app_psg_step* steps;
    unsigned int remaining;
    unsigned char channel, count, index;
} app_psg_effect;

void app_psg_effect_init(app_psg_effect* effect);
/* Validate the entire sequence before replacing the current effect. Invalid
 * requests return zero with no state/hardware changes. Count is 1..255;
 * durations are 1..65535; other fields follow app_vera_psg_set's contract. */
unsigned char app_psg_effect_start(app_psg_effect* effect, unsigned char channel,
    const app_psg_step* steps, unsigned char count);
/* Advance by elapsed units, skipping expired notes without playing them.
 * At most count steps are visited; zero elapsed does nothing. Returns active.
 * Completion and stop clear only the owned channel. Stop is idempotent. */
unsigned char app_psg_effect_tick(app_psg_effect* effect, unsigned int elapsed);
void app_psg_effect_stop(app_psg_effect* effect);

#endif
