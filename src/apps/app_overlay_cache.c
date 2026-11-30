#include "app_common.h"
#include "app_overlay.h"
#include "app_overlay_cache.h"
#include <string.h>
unsigned char app_overlay_store(unsigned char object,unsigned int offset,unsigned int length,unsigned char* fixed) {
    unsigned int at=0,n,done;
    while(at<length) {
        n=length-at; if(n>APP_OVERLAY_CACHE_BYTES) n=APP_OVERLAY_CACHE_BYTES;
        memcpy(fixed,(const void*)(APP_OVERLAY_BASE+at),n);
        if(app_mem_bank_object_write(object,offset+at,fixed,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        at+=n;
    }
    return 1;
}
