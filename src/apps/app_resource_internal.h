#ifndef APP_RESOURCE_INTERNAL_H
#define APP_RESOURCE_INTERNAL_H
#include "app_resource.h"
/* Shared single-producer stream loader. A full 65535-byte part may need another
 * read to discover EOF. A zero-size EOF part owns no object and returns id 255.
 * Bank exhaustion probes EOF through the existing file service without a
 * spare bank. If data remains, failure may consume one probe byte: callers
 * must abandon/close that stream after any error, not retry it in place. */
extern unsigned char app_resource_last_bank_status;
app_resource_status_t app_resource_load_part(unsigned char handle,const char* name,
    unsigned char* object_id,unsigned int* size);
#endif
