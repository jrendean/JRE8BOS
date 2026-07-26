#include "app_common.h"
#include "app_fat_write.h"
#include "app_status.h"

#define ECHO_BUFFER_SIZE 128

static unsigned char echo_data[ECHO_BUFFER_SIZE];

static unsigned char echo_is_current_drive(const char* path) {
    return (unsigned char)(path[1] != ':' ||
                           path[0] == 'A' || path[0] == 'a');
}

static unsigned char echo_append_arg(const char* arg, unsigned int* length, unsigned char need_space) {
    unsigned int i;

    if (need_space) {
        if (*length >= ECHO_BUFFER_SIZE) {
            return 0;
        }
        echo_data[*length] = ' ';
        (*length)++;
    }

    for (i = 0; arg[i] != '\0'; i++) {
        if (*length >= ECHO_BUFFER_SIZE) {
            return 0;
        }
        echo_data[*length] = (unsigned char)arg[i];
        (*length)++;
    }

    return 1;
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    int redirect = -1;
    unsigned char append = 0;
    unsigned char attached_output = 0;
    const char* output_filename = 0;
    int i;
    unsigned int length = 0;
    fat_status_t status;

    if (argc == 1) {
        app_putc('\n');
        app_exit_success();
        return;
    }

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '>') {
            if (redirect >= 0) {
                app_puts("Usage: echo <text> [>|>> filename]\n");
                app_exit(1);
                return;
            }
            redirect = i;
            if (argv[i][1] == '>') {
                append = 1;
                if (argv[i][2] != '\0') {
                    output_filename = argv[i] + 2;
                    attached_output = 1;
                }
            } else if (argv[i][1] != '\0') {
                output_filename = argv[i] + 1;
                attached_output = 1;
            }
        }
    }

    if (redirect >= 0 && output_filename == 0) {
        if (redirect < argc - 1) {
            output_filename = argv[redirect + 1];
        }
    }

    if (redirect >= 0 && (redirect == 1 ||
                          output_filename == 0 ||
                          (!attached_output && redirect != argc - 2) ||
                          (attached_output && redirect != argc - 1))) {
        app_puts("Usage: echo <text> [>|>> filename]\n");
        app_exit(1);
        return;
    }

    for (i = 1; i < (redirect >= 0 ? redirect : argc); i++) {
        if (!echo_append_arg(argv[i], &length, (unsigned char)(i > 1))) {
            app_puts("ECHO: line too long\n");
            app_exit(1);
            return;
        }
    }

    if (length >= ECHO_BUFFER_SIZE) {
        app_puts("ECHO: line too long\n");
        app_exit(1);
        return;
    }
    echo_data[length++] = '\n';

    if (redirect < 0) {
        for (i = 0; i < (int)length; i++) {
            app_putc((char)echo_data[i]);
        }
        app_exit_success();
        return;
    }

    if (!echo_is_current_drive(output_filename)) {
        app_puts("ECHO: bad drive\n");
        app_exit(1);
        return;
    }

    status = append ?
             app_fat_append_file(output_filename, echo_data, length) :
             app_fat_write_file_replace(output_filename, echo_data, length);
    if (status != FAT_OK) {
        app_print_fat_error("ECHO", output_filename, status);
        app_exit(1);
        return;
    }

    app_exit_success();
}
