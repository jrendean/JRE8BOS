#include "../../../apps/utils/app_mod.h"
#include <stddef.h>
/* Compiled separately into data_pcm_low. The linker aligns the whole instance,
 * so its leading caches need no per-instance 255-byte rounding reserve. C
 * remains the single authority for its size and layout. */
typedef char modplay_cache_first[(offsetof(app_mod_song,cache)==0)?1:-1];
app_mod_song modplay_song={{1}};
unsigned char modplay_song_end=1;
