#ifndef PLATFORM_H
#define PLATFORM_H

#if defined(__CC65__)
    #define PLATFORM_6502
#elif defined(__Z88DK__)
    #define PLATFORM_Z80
#else
    #error Unsupported platform
#endif

#endif