#include "app_resource_internal.h"
#include "app_control.h"

#if defined(__CC65__) && defined(JRE8BOS_APP)
#pragma data-name(push,"BANKDATA")
#endif
/* Nonreentrant loader state: initialized, nonbanked storage; OS output
 * pointers must remain valid while the bank window is mapped. */
static unsigned char banks[MEMORY_BANK_OBJECT_MAX_BANKS]={1};
static unsigned char bank_count=1;
static unsigned char allocated_for_read=1;
static unsigned char bank=1;
static unsigned int offset=1;
static unsigned int chunk=1;
static unsigned int bytes_read=1;
static unsigned int total=1;
static unsigned char status=1;
static unsigned char registered_id=1;
unsigned char app_resource_part_loader_end=1; /* Placement gate for live state. */



#define APP_RESOURCE_CHUNK_SIZE 0x1000u

unsigned char app_resource_last_bank_status;

unsigned char app_resource_bank_status(void) {
    return app_resource_last_bank_status;
}

app_resource_status_t app_resource_load_part(unsigned char handle,const char* filename,
                                             unsigned char* object_id,unsigned int* size) {
    app_resource_last_bank_status = MEMORY_BANK_OK;
    bank_count = 0;
    total = 0;
    status = APP_RESOURCE_OK;

    for (;;) {
        unsigned char bank_index = (unsigned char)(total >> 14);
        if(total==0xFFFFu) break;
        if (app_control_poll_abort()) {
            status = APP_RESOURCE_ABORTED;
            break;
        }
        allocated_for_read = 0;

        while (bank_count <= bank_index) {
            if (bank_count == MEMORY_BANK_OBJECT_MAX_BANKS) {
                status = APP_RESOURCE_TOO_LARGE;
                break;
            }
            app_resource_last_bank_status = app_mem_bank_alloc(&bank);
            if (app_resource_last_bank_status != MEMORY_BANK_OK) {
                /* An unsized stream can end exactly at this bank boundary.
                 * Probe only on exhaustion: EOF needs no bank. A data byte
                 * still means failure; callers abandon the stream on error. */
                if (app_resource_last_bank_status == MEMORY_BANK_NO_FREE) {
                    /* The failed allocation's output is no longer live; its
                     * fixed byte is safe probe scratch. banks[] owns the IDs. */
                    if (app_file_read(handle, &bank, 1, &bytes_read) != FAT_OK) {
                        status = APP_RESOURCE_FILE_ERROR;
                        break;
                    }
                    if (!bytes_read) {
                        app_resource_last_bank_status = MEMORY_BANK_OK;
                        goto loaded;
                    }
                }
                status = APP_RESOURCE_BANK_ERROR;
                break;
            }
            banks[bank_count++] = bank;
            allocated_for_read = 1;
        }
        if (status != APP_RESOURCE_OK) {
            break;
        }

        offset = (unsigned int)(total & 0x3FFFu);
        chunk = (unsigned int)(0x4000u - offset);
        if (chunk > APP_RESOURCE_CHUNK_SIZE) {
            chunk = APP_RESOURCE_CHUNK_SIZE;
        }
        if(chunk>0xFFFFu-total) chunk=0xFFFFu-total;

        if (app_mem_bank_file_read(banks[bank_index], offset, handle, chunk,
                                   &bytes_read) != FAT_OK) {
            status = APP_RESOURCE_FILE_ERROR;
            break;
        }

        if (bytes_read == 0) {
            if (allocated_for_read) {
                app_mem_bank_free(banks[--bank_count]);
            }
            break;
        }

        if (bytes_read > (unsigned int)(0xFFFFu - total)) {
            status = APP_RESOURCE_TOO_LARGE;
            break;
        }
        total = (unsigned int)(total + bytes_read);
    }

loaded:
    if (status == APP_RESOURCE_OK) {
        *size=total;
        if(!total) {*object_id=255;return APP_RESOURCE_OK;}
        /* Failed registration may write zero: never publish an unowned ID. */
        app_resource_last_bank_status = app_mem_bank_object_register(filename, total, banks,
                                                           bank_count, &registered_id);
        if (app_resource_last_bank_status == MEMORY_BANK_OK) {
            *object_id = registered_id;
        } else {
            status = app_resource_last_bank_status == MEMORY_BANK_NO_FREE ?
                APP_RESOURCE_CATALOG_FULL : APP_RESOURCE_CATALOG_ERROR;
        }
    }

    if (status != APP_RESOURCE_OK) {
        while (bank_count != 0) {
            app_mem_bank_free(banks[--bank_count]);
        }
    }

    return status;
}

void app_resource_release(unsigned char object_id) {
    app_mem_bank_object_release(object_id);
}


#if defined(__CC65__) && defined(JRE8BOS_APP)
#pragma data-name(pop)
#endif
