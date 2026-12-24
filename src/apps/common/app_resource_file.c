#include "app_resource_internal.h"
#include "app_control.h"
#if defined(__CC65__) && defined(JRE8BOS_APP)
#pragma data-name(push,"BANKDATA")
#endif
/* Nonreentrant loader state: initialized, nonbanked storage; OS output
 * pointers must remain valid while the bank window is mapped. */
static unsigned char handle=1,id=1,extra=1;static unsigned int count=1;
static app_resource_status_t status=APP_RESOURCE_OK;
unsigned char app_resource_file_loader_end=1; /* Placement gate for live state. */


void app_resource_file_release(app_resource_file* file) {
    while(file->count) app_resource_release(file->object[--file->count]);
    file->size=0;
}
unsigned char app_resource_file_trim(app_resource_file* file,unsigned long size) {
    unsigned int tail;unsigned char keep;
    if(size>file->size) return 0;
    keep=app_resource_segment(size,&tail);if(tail) ++keep;
    if(keep && app_mem_bank_object_truncate(file->object[keep-1],tail?tail:65535U)!=MEMORY_BANK_OK) return 0;
    while(file->count>keep) app_resource_release(file->object[--file->count]);
    file->size=size;return 1;
}
app_resource_status_t app_resource_file_load(const char* path,app_resource_file* file) {
    status=APP_RESOURCE_OK;app_resource_last_bank_status=MEMORY_BANK_OK;
    file->size=0;file->count=0;
    if(app_file_open_read(path,&handle)!=FAT_OK) return APP_RESOURCE_FILE_ERROR;
    for(;;) {
        if(app_control_poll_abort()) {status=APP_RESOURCE_ABORTED;break;}
        if(file->count==MEMORY_BANK_OBJECT_MAX) {
            if(app_file_read(handle,&extra,1,&count)!=FAT_OK) status=APP_RESOURCE_FILE_ERROR;
            else if(count) status=APP_RESOURCE_TOO_LARGE;
            break;
        }
        status=app_resource_load_part(handle,path,&id,&count);
        if(status!=APP_RESOURCE_OK) break;
        if(!count) break;
        file->object[file->count++]=id;
        file->size+=count;if(count<65535U) break;
    }
    app_file_close(handle);
    if(status!=APP_RESOURCE_OK) app_resource_file_release(file);
    return status;
}
static unsigned char transfer(const app_resource_file* file,unsigned long offset,
    unsigned char* data,unsigned int length,unsigned char writing) {
    unsigned char segment;unsigned int n,at;
    if(offset>file->size || (unsigned long)length>file->size-offset) return 0;
    segment=app_resource_segment(offset,&at);
    while(length) {
        if(segment>=file->count) return 0;
        n=65535U-at;if(n>length) n=length;
        if(writing) {
            if(!app_resource_write(file->object[segment],at,data,n)) return 0;
        } else if(!app_resource_read(file->object[segment],at,data,n)) return 0;
        data+=n;length-=n;at=0;++segment;
    }
    return 1;
}
unsigned char app_resource_file_read(const app_resource_file* file,unsigned long offset,
    unsigned char* data,unsigned int length) {return transfer(file,offset,data,length,0);}
unsigned char app_resource_file_write(const app_resource_file* file,unsigned long offset,
    const unsigned char* data,unsigned int length) {return transfer(file,offset,(unsigned char*)data,length,1);}

#if defined(__CC65__) && defined(JRE8BOS_APP)
#pragma data-name(pop)
#endif
