#ifndef TRANSIENT_H
#define TRANSIENT_H

#define TRANSIENT_CMDLINE_MAX 96

#if defined(_Z80)
#define TRANSIENT_CMDLINE_ADDR 0xBF80
#define TRANSIENT_CACHE_ADDR 0xBFE0
#elif defined(_6502)
#define TRANSIENT_CMDLINE_ADDR 0x5F80
#define TRANSIENT_CACHE_ADDR 0x5FE0
#else
#define TRANSIENT_CMDLINE_ADDR 0xA000
#define TRANSIENT_CACHE_ADDR 0xA060
#endif

#define transient_command_line ((char*)TRANSIENT_CMDLINE_ADDR)

typedef struct {
    char filename[13];
    unsigned int file_size;
    unsigned char valid;
} transient_cache_t;

#define transient_cache ((transient_cache_t*)TRANSIENT_CACHE_ADDR)

#endif
