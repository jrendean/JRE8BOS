#include "block_device.h"
#include "boot_handoff.h"
#include "memory_control.h"
#include "platform.h"

typedef void (*stage0_entry_t)(void);

static boot_handoff_t stage0_handoff;
static unsigned int stage0_sectors[BOOT_HANDOFF_MAX_SECTORS];

#if defined(_6502) && defined(JRE8BOS_STAGE0)
static unsigned char stage0_console_ready;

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
    entry_point();
}
