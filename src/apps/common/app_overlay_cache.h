#ifndef APP_OVERLAY_CACHE_H
#define APP_OVERLAY_CACHE_H
#ifndef APP_OVERLAY_CACHE_BYTES
#define APP_OVERLAY_CACHE_BYTES 64
#endif
#define APP_OVERLAY_CACHE_SCRATCH_BYTES 32
typedef unsigned char (*app_overlay_store_fn)(unsigned char,unsigned int,unsigned int,unsigned char*);
unsigned char app_overlay_store(unsigned char object,unsigned int offset,unsigned int length,unsigned char* fixed);
typedef struct { app_overlay_store_fn store; } app_overlay_cache_api;
#endif
