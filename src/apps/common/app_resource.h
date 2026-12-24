#ifndef APP_RESOURCE_H
#define APP_RESOURCE_H

#include "app_common.h"

typedef enum {
    APP_RESOURCE_OK = 0,
    APP_RESOURCE_FILE_ERROR,
    APP_RESOURCE_BANK_ERROR,
    APP_RESOURCE_TOO_LARGE,
    APP_RESOURCE_CATALOG_ERROR,
    APP_RESOURCE_ABORTED,
    APP_RESOURCE_CATALOG_FULL
} app_resource_status_t;

/* Loads one <=65535-byte catalog object. Link app_resource_single.c as well as
 * app_resource.c for this legacy adapter. Loaders are single-producer/nonreentrant.
 * Empty and bank-aligned EOF do not require a spare bank. Load failures close
 * the file, release partial banks and leave the caller's object ID unchanged. */
app_resource_status_t app_resource_load_file(const char* filename,
                                             unsigned char* object_id);
void app_resource_release(unsigned char object_id);
#define APP_RESOURCE_WORKSPACE_BYTES 128
/* Strict native flat-cache transfers. Nonreentrant; app_resource_transfer.c
 * requires its private workspace below $4000 (map/runtime checked). Buffers
 * already below the bank window transfer directly through the same OS ABI.
 * Returns zero on error; earlier chunks may already have been transferred. */
unsigned char app_resource_read(unsigned char object,unsigned int offset,
    unsigned char* data,unsigned int length);

unsigned char app_resource_write(unsigned char object,unsigned int offset,
    const unsigned char* data,unsigned int length);
const char* app_resource_status_text(app_resource_status_t status);
/* Raw memory-bank error from the most recent load, for diagnostics. */
unsigned char app_resource_bank_status(void);

/* Wider private file view over existing 16-bit OS catalog objects. No OS ABI
 * change or new mapper: at most four segments, subject to free catalog/banks. */
typedef struct {
    unsigned long size;
    unsigned char count,object[MEMORY_BANK_OBJECT_MAX];
} app_resource_file;
app_resource_status_t app_resource_file_load(const char* path,app_resource_file* file);
void app_resource_file_release(app_resource_file* file);
/* Shrink the logical view, truncate the last retained object and release whole
 * unused tail objects. ABI 002F required; no copy/reallocation or extra slot. */
unsigned char app_resource_file_trim(app_resource_file* file,unsigned long size);
/* Split a position in the bounded four-segment view (0..262140 inclusive). */
unsigned char app_resource_segment(unsigned long position,unsigned int* offset);
unsigned char app_resource_file_read(const app_resource_file* file,unsigned long offset,
    unsigned char* data,unsigned int length);
unsigned char app_resource_file_write(const app_resource_file* file,unsigned long offset,
    const unsigned char* data,unsigned int length);

#endif
