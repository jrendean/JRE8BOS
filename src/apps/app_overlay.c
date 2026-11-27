#include "app_common.h"
#include "app_overlay.h"
#include "app_overlay_crc.h"
#include <string.h>

static unsigned int word(const unsigned char* p) { return (unsigned int)p[0]|((unsigned int)p[1]<<8); }
void* app_overlay_load(const char* path,unsigned char kind,unsigned int api_size) {
    unsigned char header[20],handle,extra; unsigned int got,size,entry,bss,bss_size,check=0xFFFFU,i;
    fat_status_t status;
    if(app_file_open_read(path,&handle)!=FAT_OK) return 0;
    status=app_file_read(handle,header,sizeof header,&got);
    if(status!=FAT_OK || got!=sizeof header) { app_file_close(handle); return 0; }
    size=word(header+10); entry=word(header+12); bss=word(header+14); bss_size=word(header+16);
    if(memcmp(header,"J8OV",4) || header[4]!=10 ||
#if defined(_6502)
       header[5]!=1 ||
#elif defined(_Z80)
       header[5]!=2 ||
#else
#error Define an overlay board profile before building this frontend
#endif
       header[6]!=kind || header[7] || word(header+8)!=APP_OVERLAY_BASE || !size ||
       size>APP_OVERLAY_LIMIT-APP_OVERLAY_BASE || entry<APP_OVERLAY_BASE ||
       api_size>size || entry-APP_OVERLAY_BASE>size-api_size ||
#ifdef BASIC_ENGINE_BYTES
       (kind==APP_OVERLAY_BASIC && (size!=BASIC_ENGINE_BYTES || bss!=BASIC_ENGINE_BSS || bss_size!=BASIC_ENGINE_BSS_BYTES)) ||
#endif
       bss<APP_OVERLAY_BASE+size || bss>APP_OVERLAY_LIMIT || bss_size>APP_OVERLAY_LIMIT-bss) {
        app_file_close(handle); return 0;
    }
    for(i=0;i<18;++i) check=app_overlay_crc16(check,header[i]);
    /* The public reader already streams sectors. One bounded request avoids
     * restarting its FAT-chain traversal for every caller-sized chunk. */
    status=app_file_read(handle,(unsigned char*)APP_OVERLAY_BASE,size,&got);
    if(status!=FAT_OK || got!=size) { app_file_close(handle); return 0; }
    for(i=0;i<size;++i) check=app_overlay_crc16(check,((unsigned char*)APP_OVERLAY_BASE)[i]);
    status=app_file_read(handle,&extra,1,&got); app_file_close(handle);
    if(status!=FAT_OK || got || check!=word(header+18)) return 0;
    memset((void*)bss,0,bss_size);
    return (void*)entry;
}
