#ifndef TRANSIENT_H
#define TRANSIENT_H

#define TRANSIENT_CMDLINE_MAX 96

#if defined(_Z80)
#define TRANSIENT_CMDLINE_ADDR 0xFE00
#define TRANSIENT_CACHE_ADDR 0xFE80
#elif defined(_6502)
#define TRANSIENT_CMDLINE_ADDR 0x8080
#define TRANSIENT_CACHE_ADDR 0x80E0
#define TRANSIENT_LOAD_ADDR 0x2000
#define TRANSIENT_MAX_SIZE 0x5000
#else
#define TRANSIENT_CMDLINE_ADDR 0xA000
#define TRANSIENT_CACHE_ADDR 0xA060
#define TRANSIENT_LOAD_ADDR 0x8000
#define TRANSIENT_MAX_SIZE 0x1000
#endif

#if defined(_Z80)
#define TRANSIENT_LOAD_ADDR 0x2000
#define TRANSIENT_MAX_SIZE 0x1800
#endif

#define transient_command_line ((char*)TRANSIENT_CMDLINE_ADDR)

typedef struct {
    char filename[13];
    unsigned int file_size;
    unsigned char valid;
} transient_cache_t;

#define transient_cache ((transient_cache_t*)TRANSIENT_CACHE_ADDR)

#endif
