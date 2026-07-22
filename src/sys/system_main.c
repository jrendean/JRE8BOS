#include "block_device.h"
#include "commands.h"
#include "console.h"
#include "fat_read.h"
#include "memory_control.h"
#include "os.h"

#define SYS_INPUT_BUFFER 96

#if defined(_Z80)
#define PLATFORM_NAME "Z80"
#elif defined(_6502)
#define PLATFORM_NAME "6502"
#else
#define PLATFORM_NAME "unknown"
#endif

static void system_media_init(void) {
    fat_status_t status;

    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        console_puts("Media backend\n");
        return;
    }
    if (block_device_init() != BD_OK) {
        console_puts("Media block\n");
        return;
    }
    status = fat_init();
    if (status != FAT_OK) {
        console_puts("Media FAT ");
        if (status == FAT_ERR_FORMAT) {
            console_puts("format");
        } else {
            console_put_hex8((unsigned char)status);
        }
        console_putc('\n');
    }
}

void system_main(void) {
    char buffer[SYS_INPUT_BUFFER];
    unsigned char reclaim_status;

    reclaim_status = memory_reclaim_boot_rom();
    console_init();
    (void)console_autodetect_output();
    if (reclaim_status != MEMORY_RECLAIM_BOOT_ROM_DONE) {
        console_puts("ROM!\n");
    }
    os_init();
    system_media_init();
    console_puts("JRE8BOS\n");
    while (1) {
        console_puts("$ ");
        console_getline(buffer, SYS_INPUT_BUFFER);
        commands_execute(buffer);
    }
}
