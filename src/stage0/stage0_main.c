#include "block_device.h"
#include "boot_handoff.h"
#include "memory_control.h"
#include "platform.h"

typedef void (*stage0_entry_t)(void);

static boot_handoff_t stage0_handoff;
static unsigned int stage0_sectors[BOOT_HANDOFF_MAX_SECTORS];

#if defined(_6502) && defined(JRE8BOS_STAGE0)
static void stage0_raw_putc_6502(char c) {
    volatile unsigned char* acia_data = (volatile unsigned char*)0xFE40;
    volatile unsigned char* acia_status = (volatile unsigned char*)0xFE41;

    while ((*acia_status & 0x10) == 0) {
    }
    *acia_data = (unsigned char)c;
}

#else
#define stage0_raw_putc_6502(c) ((void)0)
#endif

static void stage0_putc(char c) {
#if defined(_6502) && defined(JRE8BOS_STAGE0)
    if (c == '\n') {
        stage0_raw_putc_6502('\r');
    }
    stage0_raw_putc_6502(c);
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

void stage0_main(void) {
    boot_handoff_t* handoff = BOOT_HANDOFF_PARAMS;
    unsigned int sector_idx;
    unsigned char* dest;
    block_device_status_t bd_status;
    stage0_entry_t entry_point;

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

    dest = (unsigned char*)stage0_handoff.load_addr;
    for (sector_idx = 0; sector_idx < stage0_handoff.sector_count; sector_idx++) {
        bd_status = block_device_read(stage0_sectors[sector_idx], dest);
        if (bd_status != BD_OK) {
            stage0_fail("read", (unsigned char)bd_status);
            return;
        }
        dest += 512;
    }

    entry_point = (stage0_entry_t)stage0_handoff.entry_addr;
    entry_point();
}
