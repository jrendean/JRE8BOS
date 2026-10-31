#include "block_device.h"
#include "boot_handoff.h"
#include "memory_control.h"
#include "platform.h"

typedef void (*stage0_entry_t)(void);

static boot_handoff_t stage0_handoff;
static unsigned int stage0_sectors[BOOT_HANDOFF_MAX_SECTORS];

#if defined(_Z80) && defined(JRE8BOS_STAGE0)
#define STAGE0_OVERLAP_COPY_ENABLED 1
#define STAGE0_TAIL_BUFFER_ADDR     0x2000
#define STAGE0_TRAMPOLINE_ADDR      0x1F00
#define STAGE0_ACTIVE_START_ADDR    BOOT_STAGE_LOAD_ADDR
#define STAGE0_ACTIVE_SECTOR_ADDR   (STAGE0_ACTIVE_START_ADDR & 0xFE00)
#define STAGE0_ACTIVE_END_ADDR      0xFC00
#define STAGE0_SYSTEM_LIMIT_ADDR    0xF800
#define STAGE0_TAIL_MAX_BYTES       (STAGE0_SYSTEM_LIMIT_ADDR - STAGE0_ACTIVE_SECTOR_ADDR)
#endif

#if defined(_6502) && defined(JRE8BOS_STAGE0)
#define STAGE0_6502_SYSTEM_LIMIT_ADDR 0xFE00

#pragma bss-name(push, "HIGHBSS")
static unsigned char stage0_6502_tail_buffer[512];
#pragma bss-name(pop)

static unsigned char stage0_console_ready;

static void stage0_raw_putc_6502(char c) {
    volatile unsigned char* uart_data = (volatile unsigned char*)0xFE20;
    volatile unsigned char* uart_lsr = (volatile unsigned char*)0xFE25;

    while ((*uart_lsr & 0x20) == 0) {
    }
    *uart_data = (unsigned char)c;
}

#else
#define stage0_raw_putc_6502(c) ((void)0)
#endif

static void stage0_putc(char c) {
#if defined(_6502) && defined(JRE8BOS_STAGE0)
    if (c == '\n') {
        if (stage0_console_ready) {
            platform_console_putc('\r');
        } else {
            stage0_raw_putc_6502('\r');
        }
    }
    if (stage0_console_ready) {
        platform_console_putc(c);
    } else {
        stage0_raw_putc_6502(c);
    }
#else
    if (c == '\n') {
        platform_console_putc('\r');
    }
    platform_console_putc(c);
#endif
}

static void stage0_puts(const char* s) {
    while (*s != '\0') {
        stage0_putc(*s++);
    }
}

static void stage0_hex_nibble(unsigned char value) {
    value &= 0x0F;
    stage0_putc((char)(value < 10 ? ('0' + value) : ('A' + value - 10)));
}

static void stage0_hex8(unsigned char value) {
    stage0_hex_nibble((unsigned char)(value >> 4));
    stage0_hex_nibble(value);
}

static void stage0_hex16(unsigned int value) {
    stage0_hex8((unsigned char)(value >> 8));
    stage0_hex8((unsigned char)value);
}

static void stage0_dec16(unsigned int value) {
    static const unsigned int divisors[] = { 10000, 1000, 100, 10 };
    unsigned char i;
    unsigned char started = 0;

    for (i = 0; i < sizeof(divisors) / sizeof(divisors[0]); i++) {
        unsigned char digit = 0;
        while (value >= divisors[i]) {
            value -= divisors[i];
            digit++;
        }
        if (digit != 0 || started) {
            stage0_putc((char)('0' + digit));
            started = 1;
        }
    }

    stage0_putc((char)('0' + (unsigned char)value));
}

static void stage0_fail(const char* message, unsigned char code) {
    stage0_puts("S0 ");
    stage0_puts(message);
    stage0_puts(" $");
    stage0_hex8(code);
    stage0_putc('\n');
}

static unsigned char stage0_capture_handoff(boot_handoff_t* handoff) {
    unsigned int* sectors;
    unsigned int sector_idx;

    if (handoff->magic != BOOT_HANDOFF_MAGIC) {
        stage0_fail("params", 0);
        return 0;
    }

    if (handoff->sector_count > BOOT_HANDOFF_MAX_SECTORS) {
        stage0_fail("sectors", 0);
        return 0;
    }

    stage0_handoff = *handoff;
    sectors = (unsigned int*)stage0_handoff.sector_list_addr;
    for (sector_idx = 0; sector_idx < stage0_handoff.sector_count; sector_idx++) {
        stage0_sectors[sector_idx] = sectors[sector_idx];
    }

    return 1;
}

static block_device_status_t stage0_read_sector(unsigned int lba, unsigned char* dest) {
    block_device_status_t bd_status;
    unsigned char attempt;

    for (attempt = 0; attempt < 2; attempt++) {
        bd_status = block_device_read(lba, dest);
        if (bd_status == BD_OK) {
            return BD_OK;
        }

        if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
            return bd_status;
        }
        if (block_device_init() != BD_OK) {
            return bd_status;
        }
    }

    return bd_status;
}

#if defined(STAGE0_OVERLAP_COPY_ENABLED)
static unsigned char stage0_sector_needs_tail_copy(unsigned char* dest) {
    unsigned int addr = (unsigned int)dest;
    unsigned int sector_end = addr + 511U;

    return (unsigned char)(addr < STAGE0_ACTIVE_END_ADDR &&
                           sector_end >= STAGE0_ACTIVE_START_ADDR);
}

static void stage0_copy_tail_and_jump(unsigned char* src,
                                      unsigned char* dest,
                                      unsigned int byte_count,
                                      unsigned int entry_addr) {
#if defined(_Z80)
    unsigned int src_addr = (unsigned int)src;
    unsigned int dest_addr = (unsigned int)dest;
    unsigned char* trampoline = (unsigned char*)STAGE0_TRAMPOLINE_ADDR;

    trampoline[0] = 0x21; /* LD HL,nn */
    trampoline[1] = (unsigned char)src_addr;
    trampoline[2] = (unsigned char)(src_addr >> 8);
    trampoline[3] = 0x11; /* LD DE,nn */
    trampoline[4] = (unsigned char)dest_addr;
    trampoline[5] = (unsigned char)(dest_addr >> 8);
    trampoline[6] = 0x01; /* LD BC,nn */
    trampoline[7] = (unsigned char)byte_count;
    trampoline[8] = (unsigned char)(byte_count >> 8);
    trampoline[9] = 0xED; /* LDIR */
    trampoline[10] = 0xB0;
    trampoline[11] = 0xC3; /* JP nn */
    trampoline[12] = (unsigned char)entry_addr;
    trampoline[13] = (unsigned char)(entry_addr >> 8);

    ((stage0_entry_t)trampoline)();
#else
    (void)src;
    (void)dest;
    (void)byte_count;
    (void)entry_addr;
#endif
}
#endif

void stage0_main(void) {
    boot_handoff_t* handoff = BOOT_HANDOFF_PARAMS;
    unsigned int sector_idx;
    unsigned char* dest;
    block_device_status_t bd_status;
    stage0_entry_t entry_point;
#if defined(STAGE0_OVERLAP_COPY_ENABLED)
    unsigned char* tail_buffer = (unsigned char*)STAGE0_TAIL_BUFFER_ADDR;
    unsigned char* tail_target = 0;
    unsigned int tail_bytes = 0;
#endif

#if !defined(_6502)
    platform_console_init();
#endif

#if defined(_6502)
    if (!stage0_capture_handoff(handoff)) {
        return;
    }
#endif

    if (memory_reclaim_boot_rom() != MEMORY_RECLAIM_BOOT_ROM_DONE) {
        stage0_fail("reclaim", 0);
        return;
    }

    platform_console_init();
#if defined(_6502)
    stage0_console_ready = 1;
#endif

#if !defined(_6502)
    if (!stage0_capture_handoff(handoff)) {
        return;
    }
#endif

    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        stage0_fail("media", 0);
        return;
    }

    bd_status = block_device_init();
    if (bd_status != BD_OK) {
        stage0_fail("init", (unsigned char)bd_status);
        return;
    }

    stage0_puts("Loading SYSTEM.BIN to $");
    stage0_hex16(stage0_handoff.load_addr);
    stage0_puts("... ");

    dest = (unsigned char*)stage0_handoff.load_addr;
    for (sector_idx = 0; sector_idx < stage0_handoff.sector_count; sector_idx++) {
#if defined(_6502)
        if ((unsigned int)dest + 512U > STAGE0_6502_SYSTEM_LIMIT_ADDR) {
            unsigned int image_offset = (unsigned int)(sector_idx << 9);
            unsigned int tail_bytes;
            unsigned int i;

            if (image_offset >= stage0_handoff.image_size) {
                stage0_fail("size", 0);
                return;
            }
            tail_bytes = (unsigned int)(stage0_handoff.image_size - image_offset);
            if (tail_bytes > 512U ||
                (unsigned int)dest + tail_bytes > STAGE0_6502_SYSTEM_LIMIT_ADDR) {
                stage0_fail("size", 0);
                return;
            }
            bd_status = stage0_read_sector(stage0_sectors[sector_idx],
                                           stage0_6502_tail_buffer);
            if (bd_status != BD_OK) {
                stage0_fail("read", (unsigned char)bd_status);
                return;
            }
            for (i = 0; i < tail_bytes; i++) {
                dest[i] = stage0_6502_tail_buffer[i];
            }
            dest += tail_bytes;
            continue;
        }
#endif
#if defined(STAGE0_OVERLAP_COPY_ENABLED)
        if ((unsigned int)dest + 512U > STAGE0_SYSTEM_LIMIT_ADDR) {
            stage0_fail("size", 0);
            return;
        }

        if (stage0_sector_needs_tail_copy(dest)) {
            if (tail_bytes == 0) {
                tail_target = dest;
            } else if (dest != tail_target + tail_bytes) {
                stage0_fail("layout", 0);
                return;
            }
            if (tail_bytes + 512U > STAGE0_TAIL_MAX_BYTES) {
                stage0_fail("tail", 0);
                return;
            }

            bd_status = stage0_read_sector(stage0_sectors[sector_idx], tail_buffer + tail_bytes);
            if (bd_status != BD_OK) {
                stage0_fail("read", (unsigned char)bd_status);
                return;
            }
            tail_bytes += 512U;
            dest += 512;
            continue;
        }
#endif

        bd_status = stage0_read_sector(stage0_sectors[sector_idx], dest);
        if (bd_status != BD_OK) {
            stage0_fail("read", (unsigned char)bd_status);
            return;
        }
        dest += 512;
    }

    stage0_puts("Loaded ");
    stage0_dec16(stage0_handoff.image_size);
    stage0_puts(" bytes\n");

    entry_point = (stage0_entry_t)stage0_handoff.entry_addr;
#if defined(STAGE0_OVERLAP_COPY_ENABLED)
    if (tail_bytes != 0) {
        stage0_copy_tail_and_jump(tail_buffer,
                                  tail_target,
                                  tail_bytes,
                                  stage0_handoff.entry_addr);
        return;
    }
#endif
    entry_point();
}
