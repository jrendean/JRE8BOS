#include "app_resource.h"
unsigned char app_resource_segment(unsigned long position,unsigned int* offset) {
    unsigned char segment=(unsigned char)(position>>16);
    unsigned int low=(unsigned int)position;
    /* 65536 == 65535 + 1. Avoid a long divide or repeated long subtraction. */
    if(low>=65535U-segment) {low-=65535U-segment;++segment;}
    else low+=segment;
    *offset=low;return segment;
}
