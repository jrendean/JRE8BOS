#include "app_common.h"
#include "app_settings.h"
unsigned int app_settings_read(const char* path,unsigned char* data,unsigned int capacity) {
    unsigned char handle;unsigned int count=0;fat_status_t status;
    if(app_file_open_read(path,&handle)!=FAT_OK) return 0;
    status=app_file_read(handle,data,capacity,&count);
    app_file_close(handle);
    if(status!=FAT_OK) return 0;
    return count;
}
