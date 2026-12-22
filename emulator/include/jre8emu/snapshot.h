#ifndef JRE8EMU_SNAPSHOT_H
#define JRE8EMU_SNAPSHOT_H
#include "runner.h"
#include "host_input.h"
/* On load failure the running machine, CPU, callbacks and writes are retained.
 * Load requires the same board/ROM/base SD identity. Host callbacks are rebound,
 * never persisted. The standard runner's single CPU event is supported. */
emu_result emu_snapshot_save(emu_runner *runner,emu_host_input *input,const char *path);
emu_result emu_snapshot_load(emu_runner *runner,emu_host_input *input,const char *path);
emu_result emu_snapshot_digest(emu_runner *runner,emu_host_input *input,uint8_t digest[32]);
#endif
