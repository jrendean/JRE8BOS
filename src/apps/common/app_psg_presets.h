#ifndef APP_PSG_PRESETS_H
#define APP_PSG_PRESETS_H
#include "app_psg_effect.h"
/* Shared finite resources: 1 rising pulse, 2 noise hit, 3 left/right ping.
 * One source catalog for BASIC and native applications; IDs are stable. */
#define APP_PSG_PRESET_STEPS 2
const app_psg_step* app_psg_preset(unsigned char id);
#endif
