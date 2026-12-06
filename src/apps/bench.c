#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_control.h"
#include "app_status.h"
#include "app_decimal.h"
#include "block_device.h"

#define BENCH_BUFFER_SIZE 512
#define BENCH_DEFAULT_LOOPS 1000U

static unsigned char bench_buffer[BENCH_BUFFER_SIZE];
static volatile unsigned int bench_sink;

void app_bench_marker_init(void);
void app_bench_marker_start(void);
void app_bench_marker_stop(void);

static void bench_usage(void) {
    app_puts("Usage: bench block [lba] [count]\n");
    app_puts("       bench file <file> [reps]\n");
    app_puts("       bench dir [path] [reps]\n");
    app_puts("       bench math [loops]\n");
}

static unsigned char bench_parse_optional_number(char* argv[],
                                                 int argc,
                                                 int index,
                                                 unsigned int default_value,
                                                 unsigned int* value) {
    if (argc <= index) {
        *value = default_value;
        return 1;
    }
    return (unsigned char)app_parse_number_arg(argv[index], value);
}

static const char* bench_block_status_text(block_device_status_t status) {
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

static void bench_print_result_header(const char* name) {
    app_puts("BENCH ");
    app_puts(name);
    app_puts(": ");
}

/* Totals describe completed work. Refuse overflow instead of publishing a
 * modulo count; the math sink deliberately remains a 16-bit workload. */
static unsigned char bench_add(unsigned long* total,unsigned int amount) {
    if(*total>0xFFFFFFFFUL-amount) return 0;
    *total+=amount;return 1;
}
static void bench_cmd_block(int argc, char* argv[]) {
    unsigned int lba;
    unsigned int count;
    unsigned int i;
    block_device_status_t status;

    if (argc > 4 ||
        !bench_parse_optional_number(argv, argc, 2, 0, &lba) ||
        !bench_parse_optional_number(argv, argc, 3, 1, &count) ||
        count == 0 || count-1>65535U-lba) {
        app_puts("Usage: bench block [lba] [count]\n");
        app_exit(1);
        return;
    }

    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        app_puts("BENCH block: no device\n");
        app_exit(1);
        return;
    }
    status = block_device_init();
    if (status != BD_OK) {
        app_puts("BENCH block init: ");
        app_puts(bench_block_status_text(status));
        app_putc('\n');
        app_exit(1);
        return;
    }

    app_bench_marker_start();
    for (i = 0; i < count; i++) {
        if (app_control_poll_abort()) {
            break;
        }
        status = block_device_read((unsigned int)(lba + i), bench_buffer);
        if (status != BD_OK) {
            break;
        }
    }
    app_bench_marker_stop();

    if (app_control_aborted()) {
        app_puts("BENCH: aborted\n");
        app_exit(1);
        return;
    }
    bench_print_result_header("block");
    app_put_dec16(i);
    app_puts(" sectors status ");
    app_puts(bench_block_status_text(status));
    app_putc('\n');
    app_exit(status == BD_OK ? 0 : 1);
}

static void bench_cmd_file(int argc, char* argv[]) {
    unsigned int reps;
    unsigned int rep;
    unsigned int bytes_read;
    unsigned long total_bytes = 0;
    unsigned long reads = 0;
    unsigned char handle;
    fat_status_t status = FAT_OK;
    unsigned char overflow=0;

    if ((argc != 3 && argc != 4) ||
        !bench_parse_optional_number(argv, argc, 3, 1, &reps) ||
        reps == 0) {
        app_puts("Usage: bench file <file> [reps]\n");
        app_exit(1);
        return;
    }

    app_bench_marker_start();
    for (rep = 0; rep < reps; rep++) {
        status = app_file_open_read(argv[2], &handle);
        if (status != FAT_OK) {
            break;
        }
        do {
            if (app_control_poll_abort()) {
                break;
            }
            status = app_file_read(handle, bench_buffer, sizeof(bench_buffer), &bytes_read);
            if (status != FAT_OK) {
                break;
            }
            if(!bench_add(&total_bytes,bytes_read) ||
               (bytes_read && !bench_add(&reads,1))) {overflow=1;break;}
        } while (bytes_read != 0);
        app_file_close(handle);
        if (status != FAT_OK || overflow || app_control_aborted()) {
            break;
        }
    }
    app_bench_marker_stop();

    if (app_control_aborted()) {
        app_puts("BENCH: aborted\n");
        app_exit(1);
        return;
    }
    if(overflow) {app_puts("BENCH: counter limit\n");app_exit(1);return;}
    if (status != FAT_OK) {
        app_print_fat_error("BENCH", argv[2], status);
        app_exit(1);
        return;
    }
    bench_print_result_header("file");
    app_put_dec16(rep);
    app_puts(" reps ");
    app_print_dec32(reads);
    app_puts(" reads ");
    app_print_dec32(total_bytes);
    app_puts(" bytes\n");
    app_exit_success();
}

static void bench_cmd_dir(int argc, char* argv[]) {
    const char* path = "";
    unsigned int reps = 1;
    unsigned int rep;
    unsigned long entries = 0;
    os_file_info_t info;
    unsigned char found;
    fat_status_t status = FAT_OK;
    unsigned char overflow=0;

    if (argc > 4) {
        app_puts("Usage: bench dir [path] [reps]\n");
        app_exit(1);
        return;
    }
    if (argc >= 3) {
        path = argv[2];
    }
    if (argc == 4 && !app_parse_number_arg(argv[3], &reps)) {
        app_puts("Usage: bench dir [path] [reps]\n");
        app_exit(1);
        return;
    }
    if (reps == 0) {
        app_puts("Usage: bench dir [path] [reps]\n");
        app_exit(1);
        return;
    }

    app_bench_marker_start();
    for (rep = 0; rep < reps; rep++) {
        status = app_dir_open(path);
        if (status != FAT_OK) {
            break;
        }
        while (1) {
            if (app_control_poll_abort()) {
                break;
            }
            status = app_dir_read(&info, &found);
            if (status != FAT_OK || !found) {
                break;
            }
            if(!bench_add(&entries,1)) {overflow=1;break;}
        }
        app_dir_close();
        if (status != FAT_OK || overflow || app_control_aborted()) {
            break;
        }
    }
    app_bench_marker_stop();

    if (app_control_aborted()) {
        app_puts("BENCH: aborted\n");
        app_exit(1);
        return;
    }
    if(overflow) {app_puts("BENCH: counter limit\n");app_exit(1);return;}
    if (status != FAT_OK) {
        app_print_fat_error("BENCH", path, status);
        app_exit(1);
        return;
    }
    bench_print_result_header("dir");
    app_put_dec16(rep);
    app_puts(" reps ");
    app_print_dec32(entries);
    app_puts(" entries\n");
    app_exit_success();
}

static void bench_cmd_math(int argc, char* argv[]) {
    unsigned int loops;
    unsigned int i;
    unsigned int cluster = 2;
    unsigned int skip = 0;
    unsigned int acc = 0;

    if (argc > 3 || !bench_parse_optional_number(argv, argc, 2, BENCH_DEFAULT_LOOPS, &loops)) {
        app_puts("Usage: bench math [loops]\n");
        app_exit(1);
        return;
    }

    app_bench_marker_start();
    for (i = 0; i < loops; i++) {
        if ((i & 0xFFU) == 0 && app_control_poll_abort()) {
            break;
        }
        acc += (unsigned int)(cluster >> 8);
        acc += (unsigned int)((cluster & 0x00FFU) << 1);
        acc += (unsigned int)(skip >> 9);
        acc += (unsigned int)(skip & 0x01FFU);
        cluster = (unsigned int)(cluster + 37U);
        skip = (unsigned int)(skip + 173U);
    }
    app_bench_marker_stop();

    if (app_control_aborted()) {
        app_puts("BENCH: aborted\n");
        app_exit(1);
        return;
    }
    bench_sink = acc;
    bench_print_result_header("math");
    app_put_dec16(loops);
    app_puts(" loops sink ");
    app_put_hex16(bench_sink);
    app_putc('\n');
    app_exit_success();
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    app_bench_marker_init();
    if (argc < 2) {
        bench_usage();
        app_exit(1);
        return;
    }

    if (app_strcmp(argv[1], "block") == 0) {
        bench_cmd_block(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "file") == 0) {
        bench_cmd_file(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "dir") == 0) {
        bench_cmd_dir(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "math") == 0) {
        bench_cmd_math(argc, argv);
        return;
    }

    bench_usage();
    app_exit(1);
}
