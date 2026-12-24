#ifndef BASIC_CHANNELS_H
#define BASIC_CHANNELS_H
#include "basic_runtime.h"
#include "app_text_read.h"
#define BASIC_CHANNELS 2
#define BASIC_CHANNEL_EOF 13
#define BASIC_CHANNEL_OFFSET (BASIC_STATE_OFFSET+768U)
typedef char channel_device_separate[(sizeof(basic_device_state)<=768)?1:-1];
typedef char channel_state_fits[(768+sizeof(app_text_reader)*BASIC_CHANNELS<=BASIC_STATE_BYTES)?1:-1];
void basic_channels_reset(basic*);
#endif
