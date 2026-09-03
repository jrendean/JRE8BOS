#include "app_resource.h"

#define APP_RESOURCE_CHUNK_SIZE 0x1000u

app_resource_status_t app_resource_load_file(const char* filename,
                                             unsigned char* object_id) {
    unsigned char handle;
    unsigned char banks[MEMORY_BANK_OBJECT_MAX_BANKS];
    unsigned char bank_count;
    unsigned char allocated_for_read;
    unsigned char bank;
    unsigned int offset;
    unsigned int chunk;
    unsigned int bytes_read;
    unsigned int total;
    unsigned char status;

    if (app_file_open_read(filename, &handle) != FAT_OK) {
        return APP_RESOURCE_FILE_ERROR;
    }

    bank_count = 0;
    total = 0;
    status = APP_RESOURCE_OK;

    for (;;) {
        unsigned char bank_index = (unsigned char)(total >> 14);
        allocated_for_read = 0;

        while (bank_count <= bank_index) {
            if (app_mem_bank_alloc(&bank) != MEMORY_BANK_OK) {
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

    app_file_close(handle);

    if (status == APP_RESOURCE_OK &&
        app_mem_bank_object_register(filename, total, banks, bank_count,
                                     object_id) != MEMORY_BANK_OK) {
        status = APP_RESOURCE_CATALOG_ERROR;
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

const char* app_resource_status_text(app_resource_status_t status) {
    switch (status) {
    case APP_RESOURCE_OK:
        return "ok";
    case APP_RESOURCE_FILE_ERROR:
        return "file read failed";
    case APP_RESOURCE_BANK_ERROR:
        return "bank allocation failed";
    case APP_RESOURCE_TOO_LARGE:
        return "file is larger than 64K";
    default:
        return "object catalog failed";
    }
}
