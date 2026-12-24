#ifndef BASIC_OVERLAY_H
#define BASIC_OVERLAY_H
#include "basic.h"
#include "app_overlay_cache.h"
typedef struct {
    app_overlay_cache_api cache;
    void (*init)(basic*,const basic_host*);
    unsigned char (*submit)(basic*,const char*);
    unsigned char (*load)(basic*,const char*);
    unsigned char (*resume)(basic*);
} basic_overlay_api;
#endif
