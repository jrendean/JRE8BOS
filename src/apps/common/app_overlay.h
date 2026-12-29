#ifndef APP_OVERLAY_H
#define APP_OVERLAY_H
/* Private app-local modules, not a new resident OS ABI. Both current ports
 * reserve $4200-$7CFF for one overlay and leave $7D00-$7EFF for the stack gate.
 * Header fields are explicit little-endian bytes; callable tables are C. */
#ifndef APP_OVERLAY_BASE
#define APP_OVERLAY_BASE 0x4200U
#endif
#define APP_OVERLAY_SCRATCH 0x4000U
#define APP_OVERLAY_SCRATCH_BYTES 512U
#ifndef APP_OVERLAY_LIMIT
#define APP_OVERLAY_LIMIT 0x7D00U
#endif
#ifndef APP_OVERLAY_VERSION
/* Generic consumers default to 12; VI/EDIT explicitly use 16; BASIC's private format uses 18. FWRITE stays 12. */
#define APP_OVERLAY_VERSION 12
#endif
#define APP_OVERLAY_BASIC 1
#define APP_OVERLAY_FWRITE 2
#define APP_OVERLAY_BASICIO 3
#define APP_OVERLAY_BASICSTR 4
#define APP_OVERLAY_BASICMEM 5
#define APP_OVERLAY_BASICCTL 6
#define APP_OVERLAY_BASICDEV 7
#define APP_OVERLAY_VI 8
#define APP_OVERLAY_BASICFIL 9
#define APP_OVERLAY_BASICEXT 19
#define APP_OVERLAY_BASICRTC 20
#define APP_OVERLAY_BASICNUM 21
#define APP_OVERLAY_GAMECFG 10
#define APP_OVERLAY_EDIT 11
#define APP_OVERLAY_ELIB 12
#define APP_OVERLAY_EDIALOG 17
#define APP_OVERLAY_EPROMPT 18
/* exact, when supplied, is {payload bytes, API address, BSS address, BSS bytes}. */
void* app_overlay_load(const char* path,unsigned char kind,unsigned int api_size,const unsigned int* exact);
#endif
