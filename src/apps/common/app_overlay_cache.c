#include "app_common.h"
#include "app_overlay.h"
#include "app_overlay_cache.h"
#include <string.h>
#ifdef BASIC_CACHE_INPUT
#include "../os/basic/basic_runtime.h"
#include <stddef.h>
typedef void (*capture_fn)(void);
typedef struct { const unsigned char* source; unsigned int n,done; } cache_work;
typedef char cache_work_fits[(sizeof(cache_work)<=APP_OVERLAY_CACHE_SCRATCH_BYTES-20)?1:-1];
typedef char capture_before_buffer[(offsetof(basic,io)-offsetof(basic,transfer_capture)==sizeof(void (*)(void)))?1:-1];
#define work (*(cache_work*)(APP_OVERLAY_SCRATCH+APP_OVERLAY_SCRATCH_BYTES-APP_OVERLAY_CACHE_SCRATCH_BYTES))
#define source work.source
#define n work.n
#define done work.done
#endif
unsigned char app_overlay_store(unsigned char object,unsigned int offset,unsigned int length,unsigned char* fixed) {
#ifndef BASIC_CACHE_INPUT
    unsigned int at=0,n,done;
    while(at<length) {
        n=length-at; if(n>APP_OVERLAY_CACHE_BYTES) n=APP_OVERLAY_CACHE_BYTES;
        memcpy(fixed,(const void*)(APP_OVERLAY_BASE+at),n);
        if(app_mem_bank_object_write(object,offset+at,fixed,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        at+=n;
    }
#else
    source=(const unsigned char*)APP_OVERLAY_BASE;
    while(length) {
        n=length; if(n>APP_OVERLAY_CACHE_BYTES) n=APP_OVERLAY_CACHE_BYTES;
        memcpy(fixed,source,n);
        if(app_mem_bank_object_write(object,offset,fixed,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        source+=n; offset+=n; length-=n;
        /* The checked BASIC context puts this stable callback immediately
         * before the fixed bounce buffer. It never consumes cancellation. */
        (*(capture_fn*)(fixed-sizeof(capture_fn)))();
    }
#endif
    return 1;
}
