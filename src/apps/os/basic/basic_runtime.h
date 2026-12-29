#ifndef BASIC_RUNTIME_H
#define BASIC_RUNTIME_H
#include "basic.h"
#include "app_common.h"
#include "app_overlay_cache.h"
#include "app_overlay.h"
#include "app_bitmap_text.h"
#include "app_input.h"
#include "app_graphics_session.h"
#include "app_psg_effect.h"
typedef struct {
    app_input_state_t input;
    app_graphics_session_t display;
    unsigned char color,background;
    app_psg_effect effect;
} basic_device_state;
/* Shared version-12 FWRITE reads object data through 64 fixed bytes. */
typedef char basic_writer_buffer_fits[(BASIC_IO_BYTES>=64)?1:-1];
typedef char basic_cache_buffer_fits[(BASIC_IO_BYTES>=APP_OVERLAY_CACHE_BYTES)?1:-1];

enum { BASIC_OP_DONE, BASIC_OP_INIT, BASIC_OP_LOAD, BASIC_OP_SUBMIT,
       BASIC_OP_RESUME, BASIC_OP_IO, BASIC_OP_WRITE, BASIC_OP_DEVICE,
       BASIC_OP_STOP };
/* Output data stays private until a successful CLOSE. The last path-sized
 * portion of its bank holds the destination across edits and expression calls. */
#define BASIC_OUTPUT_BASE (BASIC_GW_BYTES-8192U)
#define BASIC_OUTPUT_CAPACITY (8192U-OS_PATH_MAX)
typedef struct {
    unsigned char channel,store,printing,column;
    unsigned int used;
} basic_output;
/* SAVE and channel CLOSE cross the same resident FWRITE gateway. The
 * print mailbox is idle at commit. The loader uses only its reserved tail. */
typedef struct { unsigned char store; unsigned int length; char name[BASIC_LINE_BYTES]; } basic_write_job;
#define BASIC_WRITE_JOB (*(basic_write_job*)APP_OVERLAY_SCRATCH)
typedef char basic_write_job_fits[(sizeof(basic_write_job)<=APP_OVERLAY_SCRATCH_BYTES-APP_OVERLAY_CACHE_SCRATCH_BYTES)?1:-1];
typedef struct {
    basic interpreter;
    /* module_kind is an edit flag for SUBMIT, then an overlay index for I/O. */
    unsigned char phase, file_mode,operation,save_pending,module_kind;
    /* Graphics bits: 0 owns, 2 homes PRINT; image validity uses bits 1,3,4,5. */
    unsigned char graphics, audio, service_ready, service_operation,service_store;
    /* Input values 0..12 and EOF flags 13..14. */
    int values[15];
    unsigned char file_handles[2];
    unsigned char (*event)(os_input_event_t*);
    app_bitmap_text_cursor text_cursor;
    /* Launch-local formatting and console state survive overlay changes. */
    unsigned char print_column,lcd_ready;
    /* The extra object holds the executable copy, names and arrays.
     * gw_store names the inactive member of the source pair during a run. */
    unsigned char gw_store,gw_swapped;
    void* (*load_aux)(const char*,unsigned char,unsigned int,const unsigned int*);
    basic_output output;
} basic_runtime;
#define BASIC_GW_NAME_BYTES 42
#define BASIC_GW_ARRAY_START (BASIC_PROGRAM_BYTES+2U+2U*26U*BASIC_GW_NAME_BYTES)
#define BASIC_GW_BYTES 65535U
typedef struct { app_overlay_cache_api cache; unsigned char (*next)(basic_runtime*); } basic_control_api;
typedef struct { app_overlay_cache_api cache; void (*execute)(basic_runtime*); } basic_device_api;

void basic_sprite_execute(basic_runtime*);

/* The source still has its full 32 KiB. BASIC-A's additional banks hold
 * private service state and checked module caches, never source bytes. */
#define BASIC_STATE_OFFSET 32768U
#define BASIC_STATE_BYTES 1024U
#define BASIC_INPUT_OFFSET 49152U
#define BASIC_INPUT_BYTES 8192U
#define BASIC_CONTROL_OFFSET 57344U
#define BASIC_DEVICE_OFFSET 33792U
#define BASIC_SPRITE_IMAGE_MASK(n) ((unsigned char)((n)?(4u<<(n)):2u))
#define BASIC_SPRITE_IMAGE_ADDRESS(n) (0x1D000UL+(unsigned int)(n)*128U)
#endif
