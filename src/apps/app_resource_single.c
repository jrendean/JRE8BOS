#include "app_resource_internal.h"
/* Optional legacy single-object adapter. Segmented users do not link it. */
app_resource_status_t app_resource_load_file(const char* filename,unsigned char* object_id) {
    unsigned char handle,id,extra;unsigned int count,size;
    app_resource_status_t status;
    app_resource_last_bank_status=MEMORY_BANK_OK;
    if(app_file_open_read(filename,&handle)!=FAT_OK) return APP_RESOURCE_FILE_ERROR;
    status=app_resource_load_part(handle,filename,&id,&size);
    if(status==APP_RESOURCE_OK && !size) {
        app_resource_last_bank_status=app_mem_bank_object_register(filename,0,0,0,&id);
        if(app_resource_last_bank_status!=MEMORY_BANK_OK) status=app_resource_last_bank_status==MEMORY_BANK_NO_FREE?APP_RESOURCE_CATALOG_FULL:APP_RESOURCE_CATALOG_ERROR;
    }
    if(status==APP_RESOURCE_OK && size==65535U) {
        if(app_file_read(handle,&extra,1,&count)!=FAT_OK) status=APP_RESOURCE_FILE_ERROR;
        else if(count) status=APP_RESOURCE_TOO_LARGE;
        if(status!=APP_RESOURCE_OK) app_resource_release(id);
    }
    app_file_close(handle);
    if(status==APP_RESOURCE_OK) *object_id=id;
    return status;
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
        return "file exceeds resource capacity";
    case APP_RESOURCE_ABORTED:
        return "aborted";
    case APP_RESOURCE_CATALOG_FULL:
        return "object catalog full (BANK LIST)";
    default:
        return "object catalog failed";
    }
}

