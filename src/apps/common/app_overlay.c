#include "app_common.h"
#include "app_overlay.h"
#include "app_overlay_crc.h"
#include "app_overlay_cache.h"
#include <string.h>
#if defined(APP_OVERLAY_PICKER_SUPPORT) || defined(APP_OVERLAY_BASIC_MATH)
#define LOAD_BASE load_base
#define LOAD_LIMIT load_limit
#else
#define LOAD_BASE APP_OVERLAY_BASE
#define LOAD_LIMIT APP_OVERLAY_LIMIT
#endif
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
/* BASIC's fixed input code remains callable while this payload is replaced. */
extern void basic_input_capture(void);
#endif

#if defined(BASIC_CACHE_INPUT) || defined(APP_OVERLAY_NATIVE_HEADER)
/* Both current targets use native little-endian 16-bit words. Keep the raw
 * bytes for CRC and compare; use the same header storage for decoded fields. */
typedef union { unsigned char bytes[20]; unsigned int words[10]; } overlay_header;
typedef char header_word_size[(sizeof(unsigned int)==2)?1:-1];
#define header h.bytes
#define size h.words[5]
#define entry h.words[6]
#define bss h.words[7]
#define bss_size h.words[8]
#else
static unsigned int word(const unsigned char* p) { return (unsigned int)p[0]|((unsigned int)p[1]<<8); }
#endif
#if defined(BASIC_CACHE_INPUT) && defined(_6502)
typedef struct {
    unsigned int got,check,i,limit;
    fat_status_t status;
    unsigned char handle,extra;
} overlay_load_work;
typedef char loader_scratch_fits[(sizeof(overlay_load_work)+sizeof(overlay_header)<=APP_OVERLAY_CACHE_SCRATCH_BYTES)?1:-1];
#endif
#if defined(APP_OVERLAY_BASIC_MATH) && defined(__CC65__)
#pragma register-vars (on)
#endif
void* app_overlay_load(const char* path,unsigned char kind,unsigned int api_size,const unsigned int* exact) {
#if defined(APP_OVERLAY_BASIC_MATH) && defined(__CC65__)
    register unsigned int load_base,load_limit;
#elif defined(APP_OVERLAY_PICKER_SUPPORT) || defined(APP_OVERLAY_BASIC_MATH)
    unsigned int load_base,load_limit;
#endif
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
    unsigned int count;
#ifndef _6502
    unsigned int limit;
#endif
#endif
#if defined(BASIC_CACHE_INPUT) && defined(_6502)
    /* Loader and cache store run sequentially. Capture never calls either.
     * Share their first 12 scratch bytes; keep the checked header above them. */
#define h (*(overlay_header*)(APP_OVERLAY_SCRATCH+APP_OVERLAY_SCRATCH_BYTES-sizeof(overlay_header)))
#define loader_work (*(overlay_load_work*)(APP_OVERLAY_SCRATCH+APP_OVERLAY_SCRATCH_BYTES-APP_OVERLAY_CACHE_SCRATCH_BYTES))
#define handle loader_work.handle
#define extra loader_work.extra
#define got loader_work.got
#define check loader_work.check
#define i loader_work.i
#define limit loader_work.limit
#define status loader_work.status
    check=0xFFFFU;
#else
#if defined(BASIC_CACHE_INPUT) || defined(APP_OVERLAY_NATIVE_HEADER)
    overlay_header h;
    unsigned char handle,extra; unsigned int got,check=0xFFFFU,i;
#else
    unsigned char header[20],handle,extra; unsigned int got,size,entry,bss,bss_size,check=0xFFFFU,i;
#endif
    fat_status_t status;
#endif
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
    basic_input_capture();
#endif
#if defined(APP_OVERLAY_PICKER_SUPPORT) || defined(APP_OVERLAY_BASIC_MATH)
#ifdef APP_OVERLAY_BASIC_MATH
    load_base=APP_OVERLAY_BASE; load_limit=APP_OVERLAY_LIMIT;
    if(kind==APP_OVERLAY_BASICNUM) { load_base=0x1000U; load_limit=0x2600U; }
#elif defined(APP_OVERLAY_DIALOG_SUPPORT)
    load_base=kind>=13?0x1000U:APP_OVERLAY_BASE;
#else
    load_base=kind==13?0x1000U:APP_OVERLAY_BASE;
#endif
#ifndef APP_OVERLAY_BASIC_MATH
    load_limit=load_base==0x1000U?0x2600U:APP_OVERLAY_LIMIT;
#endif
#endif
    if(app_file_open_read(path,&handle)!=FAT_OK) return 0;
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
    basic_input_capture();
#endif
#if defined(BASIC_CACHE_INPUT) || defined(APP_OVERLAY_NATIVE_HEADER)
    if(app_file_read(handle,header,sizeof header,&got)!=FAT_OK || got!=sizeof header) goto failed;
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
    basic_input_capture();
#endif
#else
    status=app_file_read(handle,header,sizeof header,&got);
    if(status!=FAT_OK || got!=sizeof header) goto failed;
#endif
#if !defined(BASIC_CACHE_INPUT) && !defined(APP_OVERLAY_NATIVE_HEADER)
    size=word(header+10); entry=word(header+12); bss=word(header+14); bss_size=word(header+16);
#endif
    if(memcmp(header,"J8OV",4) ||
#if APP_OVERLAY_VERSION == 12
       header[4]!=12 ||
#else
       header[4]!=((kind==APP_OVERLAY_FWRITE
#ifdef APP_OVERLAY_PICKER_SUPPORT
                    || kind==13
#endif
                   )?12:APP_OVERLAY_VERSION) ||
#endif
#if defined(_6502)
       header[5]!=1 ||
#elif defined(_Z80)
       header[5]!=2 ||
#else
#error Define an overlay board profile before building this frontend
#endif
       header[6]!=kind || header[7] ||
#if defined(BASIC_CACHE_INPUT) || defined(APP_OVERLAY_NATIVE_HEADER)
       h.words[4]!=LOAD_BASE || !size ||
#else
       word(header+8)!=LOAD_BASE || !size ||
#endif
       size>LOAD_LIMIT-LOAD_BASE ||
       /* BASIC fixes the two bases at $1000 and $4200. A low entry
        * underflows to >= $BE00 and fails the unsigned offset check. */
#ifndef APP_OVERLAY_BASIC_MATH
       entry<LOAD_BASE ||
#endif
       api_size>size || entry-LOAD_BASE>size-api_size ||
       bss<LOAD_BASE+size || bss>LOAD_LIMIT || bss_size>LOAD_LIMIT-bss) {
        goto failed;
    }
    /* These two CPUs store the four native 16-bit metadata words in the same
     * little-endian order as the checked header. Keep the byte-decoding path
     * for future targets. */
#if defined(BASIC_CACHE_INPUT) || defined(APP_OVERLAY_NATIVE_HEADER)
    if(exact && memcmp(header+10,exact,8)) goto failed;
#else
    if(exact) for(i=0;i<4;++i) if(word(header+10+i*2)!=exact[i]) {
        goto failed;
    }
#endif
    for(i=0;i<18;++i) check=app_overlay_crc16(check,header[i]);
    /* The 20-byte header leaves 492 payload bytes in its sector. Finish that
     * sector first; subsequent bounded reads start at sector boundaries. */
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
    limit=512-sizeof header;
    for(i=0;i<size;limit=512) {
        count=size-i; if(count>limit) count=limit;
        status=app_file_read(handle,(unsigned char*)LOAD_BASE+i,count,&got);
        if(status!=FAT_OK || got!=count) goto failed;
        i+=count; basic_input_capture();
    }
#else
    status=app_file_read(handle,(unsigned char*)LOAD_BASE,size,&got);
    if(status!=FAT_OK || got!=size) goto failed;
#endif
    for(i=0;i<size;++i) {
        check=app_overlay_crc16(check,((unsigned char*)LOAD_BASE)[i]);
#if !defined(APP_OVERLAY_NO_INPUT_CAPTURE)
        if(!(i&255)) basic_input_capture();
#endif
    }
    status=app_file_read(handle,&extra,1,&got); app_file_close(handle);
    if(status!=FAT_OK || got || check!=
#if defined(BASIC_CACHE_INPUT) || defined(APP_OVERLAY_NATIVE_HEADER)
       h.words[9]
#else
       word(header+18)
#endif
       ) return 0;
    memset((void*)bss,0,bss_size);
    return (void*)entry;
failed:
    app_file_close(handle); return 0;
}
