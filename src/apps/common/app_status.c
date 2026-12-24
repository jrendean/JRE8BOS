#include "app_status.h"
#include "app_common.h"

const char* app_fat_status_text(fat_status_t status) {
    switch (status) {
        case FAT_OK:
            return "ok";
        case FAT_ERR_MEDIA:
            return "media";
        case FAT_ERR_FORMAT:
            return "format";
        case FAT_ERR_NOTFOUND:
            return "notfound";
        case FAT_ERR_READ:
            return "read";
        case FAT_ERR_DENIED:
            return "denied";
        case FAT_ERR_EXISTS:
            return "exists";
        case FAT_ERR_NOTEMPTY:
            return "notempty";
        case FAT_ERR_CANCELLED:
            return "aborted";
    }

    return "unknown";
}

void app_print_fat_error(const char* command, const char* target, fat_status_t status) {
    app_puts(command);
    app_puts(": ");
    if (target != 0 && target[0] != '\0') {
        app_puts(target);
        app_putc(' ');
    }
    app_puts(app_fat_status_text(status));
    app_putc('\n');
}
