#include "app_pcm.h"
/* Immutable gain maps live in the same auxiliary window as the picker,
 * after browsing ends. Loading them once keeps the playback loop unchanged.
 * Build gates require levels at $1100; byte oracle checks the full table. */
#define APP_PCM_GAIN_MODULE
/* Serialized native pointer at the API, followed by page padding. Both current
 * targets are little-endian; the independent build gate checks the address. */
const unsigned char app_overlay_api[256]={0,17};
#include "app_pcm_gain_table.h"
