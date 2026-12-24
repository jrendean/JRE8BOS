#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "block_device.h"

static unsigned char sd_sector_buffer[512];

static const char* block_status_text(block_device_status_t status) {
    switch (status) {
        case BD_OK:
            return "ok";
        case BD_ERR_MEDIA:
            return "media";
        case BD_ERR_IO:
            return "io";
        case BD_ERR_TIMEOUT:
            return "timeout";
    }

    return "unknown";
}

static const char* block_backend_name(block_device_backend_t backend) {
    (void)backend;
    return "vera";
}

static unsigned char parse_block_backend_arg(const char* s, block_device_backend_t* backend) {
    if (app_strcmp(s, "vera") == 0) {
        *backend = BLOCK_DEVICE_BACKEND_VERA_SD;
        return 1;
    }

    return 0;
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    unsigned int lba = 0;
    unsigned char i;
    unsigned char arg_index = 1;
    block_device_backend_t backend = BLOCK_DEVICE_BACKEND_VERA_SD;
    block_device_status_t status;

    if (argc > 3) {
        app_puts("Usage: sd [vera] [lba]\n");
        return;
    }

    if (argc > arg_index && parse_block_backend_arg(argv[arg_index], &backend)) {
        arg_index++;
    }

    if (argc > arg_index) {
        if (!app_parse_address_arg(argv[arg_index], &lba)) {
            app_puts("ERR: bad LBA ");
            app_puts(argv[arg_index]);
            app_putc('\n');
            return;
        }
        arg_index++;
    }

    if (argc != arg_index) {
        app_puts("Usage: sd [vera] [lba]\n");
        return;
    }

    if (!block_device_set_backend(backend)) {
        app_puts("ERR: SD device not supported\n");
        return;
    }

    status = block_device_init();
    if (status != BD_OK) {
        app_puts("SD ");
        app_puts(block_backend_name(backend));
        app_puts(" init: ");
        app_puts(block_status_text(status));
        app_putc('\n');
        return;
    }

    status = block_device_read(lba, sd_sector_buffer);
    if (status != BD_OK) {
        app_puts("SD ");
        app_puts(block_backend_name(backend));
        app_puts(" read: ");
        app_puts(block_status_text(status));
        app_putc('\n');
        return;
    }

    app_puts("SD[");
    app_puts(block_backend_name(backend));
    app_puts(":$");
    app_put_hex16(lba);
    app_puts("]:");
    for (i = 0; i < 16; i++) {
        app_putc(' ');
        app_put_hex8(sd_sector_buffer[i]);
    }
    app_puts(" sig=");
    app_put_hex8(sd_sector_buffer[510]);
    app_put_hex8(sd_sector_buffer[511]);
    app_putc('\n');
}
