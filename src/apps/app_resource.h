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

/* Loads a file into allocated banked RAM and registers it as a catalog object. */
app_resource_status_t app_resource_load_file(const char* filename,
                                             unsigned char* object_id);
void app_resource_release(unsigned char object_id);
/* Strict native flat-cache transfers. Nonreentrant; app_resource_transfer.c
 * requires its private 128-byte workspace below $4000 (map/runtime checked).
 * Returns zero on error; earlier chunks may already have been transferred. */
unsigned char app_resource_read(unsigned char object,unsigned int offset,
    unsigned char* data,unsigned int length);

unsigned char app_resource_write(unsigned char object,unsigned int offset,
    const unsigned char* data,unsigned int length);
const char* app_resource_status_text(app_resource_status_t status);
/* Raw memory-bank error from the most recent load, for diagnostics. */
unsigned char app_resource_bank_status(void);

#endif
