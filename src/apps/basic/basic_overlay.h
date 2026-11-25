#ifndef BASIC_OVERLAY_H
#define BASIC_OVERLAY_H
#include "basic.h"
typedef struct {
    void (*init)(basic*,const basic_host*);
    unsigned char (*submit)(basic*,const char*);
    unsigned char (*load)(basic*,const char*);
    void (*report)(basic*);
} basic_overlay_api;
#endif
