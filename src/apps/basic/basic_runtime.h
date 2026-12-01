#ifndef BASIC_RUNTIME_H
#define BASIC_RUNTIME_H
#include "basic.h"
#include "app_common.h"
#include "app_overlay_cache.h"
/* Shared version-12 FWRITE reads object data through 64 fixed bytes. */
typedef char basic_writer_buffer_fits[(BASIC_IO_BYTES>=64)?1:-1];
typedef char basic_cache_buffer_fits[(BASIC_IO_BYTES>=APP_OVERLAY_CACHE_BYTES)?1:-1];

enum { BASIC_OP_DONE, BASIC_OP_INIT, BASIC_OP_LOAD, BASIC_OP_SUBMIT,
       BASIC_OP_RESUME, BASIC_OP_IO, BASIC_OP_WRITE, BASIC_OP_DEVICE,
       BASIC_OP_STOP };
typedef struct {
    basic interpreter;
    /* module_kind is an edit flag for SUBMIT, then an overlay index for I/O. */
    unsigned char phase, file_mode,operation,save_pending,module_kind;
    /* graphics bit 0 owns the session; bit 1 validates the loaded sprite image. */
    unsigned char graphics, audio, service_ready, service_operation,service_store;
    int values[13];
    unsigned char (*event)(os_input_event_t*);
} basic_runtime;
typedef struct { app_overlay_cache_api cache; unsigned char (*next)(basic_runtime*); } basic_control_api;
typedef struct { app_overlay_cache_api cache; void (*execute)(basic_runtime*); } basic_device_api;

/* The source still has its full 32 KiB. BASIC-A's additional banks hold
 * private service state and checked module caches, never source bytes. */
#define BASIC_STATE_OFFSET 32768U
#define BASIC_STATE_BYTES 1024U
#define BASIC_INPUT_OFFSET 40960U
#define BASIC_INPUT_BYTES 8192U
#define BASIC_CONTROL_OFFSET 33792U
#define BASIC_DEVICE_OFFSET 49152U
#endif
