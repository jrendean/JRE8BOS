#include "block_device.h"
#include "commands.h"
#include "console.h"
#include "fat_read.h"
#include "fs_workspace.h"
#include "os.h"
#include "sys_input.h"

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
    fs_mount_workspace_enter();
    status = fat_init();
    fs_mount_workspace_leave();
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

static void system_print_prompt(void) {
    char cwd[OS_PATH_MAX];

    os_getcwd(cwd, sizeof(cwd));
    console_puts("A:\\");
    if (cwd[0] != '\0') {
        console_puts(cwd);
    }
    console_putc('>');
}

void system_main(void) {
    char buffer[SYS_INPUT_BUFFER];

    console_init();
    os_init();
    sys_input_init();
    system_media_init();
    sys_input_preferences_invalidate();
    console_puts("JRE8BOS\n");
    while (1) {
        sys_input_preferences_reload();
        system_print_prompt();
        console_getline_shell(buffer, SYS_INPUT_BUFFER);
        commands_execute(buffer);
    }
}
