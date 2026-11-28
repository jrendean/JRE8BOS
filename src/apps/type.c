#include "app_common.h"
#include "app_status.h"
#include "app_control.h"

#define TYPE_BUFFER_SIZE 64

#if !defined(_Z80)
static unsigned char type_buffer[TYPE_BUFFER_SIZE];
#endif

static void type_print_bank_error(unsigned char status) {
    app_puts("TYPE: bank object ");
    switch (status) {
        case MEMORY_BANK_UNSUPPORTED:
            app_puts("unsupported");
            break;
        case MEMORY_BANK_RESERVED:
            app_puts("reserved");
            break;
        case MEMORY_BANK_NO_FREE:
            app_puts("full");
            break;
        case MEMORY_BANK_NOT_FOUND:
            app_puts("missing");
            break;
        case MEMORY_BANK_IN_USE:
            app_puts("owned");
            break;
        case MEMORY_BANK_BAD_RANGE:
        default:
            app_puts("range");
            break;
    }
    app_putc('\n');
}

static unsigned char type_object(unsigned char object_id) {
#if defined(_Z80)
    unsigned char type_buffer[TYPE_BUFFER_SIZE];
#endif
    memory_bank_object_info_t object;
    unsigned int offset = 0;
    unsigned char last_char = '\0';
    unsigned char status = app_mem_bank_object_get(object_id, &object);

    if (status != MEMORY_BANK_OK) {
        type_print_bank_error(status);
        return 0;
    }

    while (offset < object.size) {
        unsigned int request = TYPE_BUFFER_SIZE;
        unsigned int bytes_read;
        unsigned int i;

        if (app_control_poll_abort()) {
            app_puts("\nTYPE: aborted\n");
            return 0;
        }

        if (request > (unsigned int)(object.size - offset)) {
            request = (unsigned int)(object.size - offset);
        }

        status = app_mem_bank_object_read(object_id,
                                          offset,
                                          type_buffer,
                                          request,
                                          &bytes_read);
        if (status != MEMORY_BANK_OK) {
            type_print_bank_error(status);
            return 0;
        }
        if (bytes_read == 0) {
            break;
        }

        for (i = 0; i < bytes_read; i++) {
            last_char = type_buffer[i];
            app_putc((char)last_char);
        }
        offset = (unsigned int)(offset + bytes_read);
    }

    if (last_char != '\0' && last_char != '\n') {
        app_putc('\n');
    }
    return 1;
}

void transient_main(void) {
#if defined(_Z80)
    unsigned char type_buffer[TYPE_BUFFER_SIZE];
#endif
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int i;
    unsigned char handle;
    unsigned char last_char = '\0';

    if (argc != 2) {
        app_puts("Usage: TYPE <filename|@object>\n");
        app_exit(1);
        return;
    }

    if (argv[1][0] == '@') {
        unsigned char object_id;

        if (!app_parse_number_u8_arg(&argv[1][1], &object_id)) {
            app_puts("TYPE: bad object id\n");
            app_exit(1);
            return;
        }
        app_exit(type_object(object_id) ? 0 : 1);
        return;
    }

    status = app_file_open_read(argv[1], &handle);
    if (status != FAT_OK) {
        app_print_fat_error("TYPE", argv[1], status);
        app_exit(1);
        return;
    }

    do {
        if (app_control_poll_abort()) {
            app_file_close(handle);
            app_puts("\nTYPE: aborted\n");
            app_exit(1);
            return;
        }
        status = app_file_read(handle, type_buffer, sizeof(type_buffer), &bytes_read);
        if (status != FAT_OK) {
            app_file_close(handle);
            app_print_fat_error("TYPE", argv[1], status);
            app_exit(1);
            return;
        }

        for (i = 0; i < bytes_read; i++) {
            last_char = type_buffer[i];
            app_putc((char)last_char);
        }
    } while (bytes_read != 0);

    app_file_close(handle);
    if (last_char != '\0' && last_char != '\n') {
        app_putc('\n');
    }
    app_exit_success();
}
