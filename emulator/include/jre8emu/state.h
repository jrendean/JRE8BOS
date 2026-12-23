#ifndef JRE8EMU_STATE_H
#define JRE8EMU_STATE_H
#include "hash.h"
#include <stddef.h>
typedef struct emu_state_stream {
    FILE *file; emu_sha256 hash; bool reading,failed; unsigned version;
} emu_state_stream;
typedef struct { size_t offset,count; unsigned width; } emu_state_field;
#define EMU_FIELD(T,F,W) {offsetof(T,F),sizeof(((T *)0)->F)/(W),W}
#define EMU_BOOL(T,F) {offsetof(T,F),sizeof(((T *)0)->F),5}
void emu_state_bytes(emu_state_stream *stream,void *bytes,size_t count);
void emu_state_fields(emu_state_stream *stream,void *object,const emu_state_field *fields,size_t count);
#define EMU_FIELDS(S,O,F) emu_state_fields(S,O,F,sizeof(F)/sizeof *(F))
struct emu_runner_tag;
/* Versioned snapshots encode fields explicitly, including internal CPU steps,
 * device half-transactions and SD writes. No function pointers/native padding. */
#endif
