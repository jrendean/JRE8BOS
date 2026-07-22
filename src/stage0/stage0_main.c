#include "block_device.h"
#include "boot_handoff.h"
#include "memory_control.h"
#include "platform.h"

typedef void (*stage0_entry_t)(void);

static void stage0_putc(char c) {
    if (c == '\n') {
        platform_console_putc('\r');
    }
    platform_console_putc(c);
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

void stage0_main(void) {
    boot_handoff_t* handoff = BOOT_HANDOFF_PARAMS;
    unsigned int* sectors;
    unsigned int sector_idx;
    unsigned char* dest;
    block_device_status_t bd_status;
    stage0_entry_t entry_point;

    if (handoff->magic != BOOT_HANDOFF_MAGIC) {
        platform_console_init();
        stage0_fail("params", 0);
        return;
    }

    if (memory_reclaim_boot_rom() != MEMORY_RECLAIM_BOOT_ROM_DONE) {
        stage0_fail("reclaim", 0);
        return;
    }

    platform_console_init();

    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        stage0_fail("media", 0);
        return;
    }

    bd_status = block_device_init();
    if (bd_status != BD_OK) {
        stage0_fail("init", (unsigned char)bd_status);
        return;
    }

    sectors = (unsigned int*)handoff->sector_list_addr;
    dest = (unsigned char*)handoff->load_addr;
    for (sector_idx = 0; sector_idx < handoff->sector_count; sector_idx++) {
        bd_status = block_device_read(sectors[sector_idx], dest);
        if (bd_status != BD_OK) {
            stage0_fail("read", (unsigned char)bd_status);
            return;
        }
        dest += 512;
    }

    entry_point = (stage0_entry_t)handoff->entry_addr;
    entry_point();
}
