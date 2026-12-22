#ifndef JRE8EMU_REPLAY_H
#define JRE8EMU_REPLAY_H
#include "snapshot.h"
typedef enum { EMU_INPUT_KEY,EMU_INPUT_MOUSE,EMU_INPUT_PAD,EMU_INPUT_SERIAL,
    EMU_INPUT_RELEASE,EMU_INPUT_DRAIN,EMU_INPUT_WHEEL } emu_input_kind;
typedef struct { emu_tick tick; uint32_t kind; int32_t a,b,c; } emu_input_event;
typedef struct {
    emu_input_event *events; uint32_t count,capacity,index;
    uint8_t initial_digest[32]; bool started,failed;
} emu_replay;
void emu_replay_init(emu_replay *replay);
void emu_replay_free(emu_replay *replay);
emu_result emu_replay_begin(emu_replay *replay,emu_runner *runner,emu_host_input *input);
emu_result emu_replay_append(emu_replay *replay,emu_input_event event);
emu_result emu_replay_save(emu_replay *replay,const char *path);
emu_result emu_replay_load(emu_replay *replay,const char *path);
emu_result emu_replay_run(emu_replay *replay,emu_runner *runner,emu_host_input *input,uint64_t cycles);
#endif
