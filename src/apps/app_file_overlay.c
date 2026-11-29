#include "app_fat_write.h"
#include "app_file_overlay.h"
#include "app_common.h"
#include <string.h>
typedef struct { unsigned char object; unsigned int length; unsigned char* buffer; } object_source;
static fat_status_t read_object(void* context,unsigned int offset,unsigned char* out,unsigned int length) {
    object_source* source=(object_source*)context; unsigned int n,done;
    if(offset>source->length || length>source->length-offset) return FAT_ERR_READ;
    while(length) {
        n=length>64?64:length;
        if(app_mem_bank_object_read(source->object,offset,source->buffer,n,&done)!=MEMORY_BANK_OK || done!=n)
            return FAT_ERR_READ;
        memcpy(out,source->buffer,n); out+=n; offset+=n; length-=n;
    }
    return FAT_OK;
}
static fat_status_t replace_object(const char* name,unsigned char object,unsigned int length,unsigned char* buffer) {
    object_source source;
    source.object=object; source.length=length; source.buffer=buffer;
    return app_fat_write_file_source(name,read_object,&source,length);
}
const app_file_overlay_api app_overlay_api={app_fat_write_file_source,replace_object};
