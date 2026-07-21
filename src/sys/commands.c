#include "commands.h"
#include "console.h"
#include "block_device.h"
#include "fat_read.h"
#include "platform.h"
#include "transient.h"
#include "sys_util.h"

#define INPUT_BUFFER 96
#define MAX_COMMAND_ARGS 20
#define COMMAND_CACHE_MAX 12
#define SHELL_DIR_MAX COMMAND_CACHE_MAX
#define SHELL_TYPE_BUFFER_SIZE 64
#define SHELL_DIR_COLUMNS 4

#if defined(_Z80)
#define TRANSIENT_LOAD_ADDR 0x2000
#define TRANSIENT_MAX_BYTES 0x1800
#elif defined(_6502)
#define TRANSIENT_LOAD_ADDR 0x8100
#define TRANSIENT_MAX_BYTES 0x6F00
#else
#define TRANSIENT_LOAD_ADDR 0xA000
#define TRANSIENT_MAX_BYTES 0x1000
#endif

#if defined(JRE_TRACE)
#define trace_puts console_puts
#define trace_putc console_putc
#define trace_put_hex16 console_put_hex16
#else
#define trace_puts(s) ((void)0)
#define trace_putc(c) ((void)0)
#define trace_put_hex16(v) ((void)0)
#endif

typedef void (*command_handler_t)(int argc, char* argv[]);

typedef struct {
    const char* name;
    command_handler_t handler;
    const char* help;
} command_entry_t;

static void command_help(int argc, char* argv[]);
static void command_dir(int argc, char* argv[]);
static void command_load(int argc, char* argv[]);
static void command_type(int argc, char* argv[]);
static void command_run(int argc, char* argv[]);
static void command_console(int argc, char* argv[]);

static const command_entry_t command_table[] = {
    { "help", command_help, "help" },
    { "console", command_console, "console out s|v|b" },
    { "dir", command_dir, "dir" },
    { "load", command_load, "load file [addr]" },
    { "type", command_type, "type file" },
    { "run", command_run, "run [addr]" },
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static unsigned int loaded_entry_address;
static unsigned int loaded_byte_count;
static unsigned char has_loaded_entry;
static fat_dirent_t media_file_entry;

#define command_cache ((fat_dirent_t*)TRANSIENT_LOAD_ADDR)
#define shell_type_buffer ((unsigned char*)((unsigned char*)TRANSIENT_LOAD_ADDR + (COMMAND_CACHE_MAX * sizeof(fat_dirent_t))))

static unsigned int command_cache_count;
static unsigned char command_cache_valid;
static unsigned char command_cache_full;

static const char* fat_status_text(fat_status_t status) {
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
    }

    return "unknown";
}

static unsigned char ascii_name_equals(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (sys_ascii_upper_char(*a) != sys_ascii_upper_char(*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return (unsigned char)(*a == '\0' && *b == '\0');
}

static unsigned char filename_has_com_extension(const char* filename) {
    unsigned int i = 0;

    while (filename[i] != '\0') {
        if (filename[i] == '.') {
            return (unsigned char)(sys_ascii_upper_char(filename[i + 1]) == 'C' &&
                                   sys_ascii_upper_char(filename[i + 2]) == 'O' &&
                                   sys_ascii_upper_char(filename[i + 3]) == 'M' &&
                                   filename[i + 4] == '\0');
        }
        i++;
    }

    return 0;
}

static unsigned char transient_cache_matches(const char* filename) {
    transient_cache_t* cache = transient_cache;
    unsigned int i = 0;

    if (!cache->valid) {
        return 0;
    }

    while (filename[i] != '\0' || cache->filename[i] != '\0') {
        if (filename[i] != cache->filename[i]) {
            return 0;
        }
        i++;
        if (i >= sizeof(transient_cache->filename)) {
            return 0;
        }
    }

    return 1;
}

static void transient_set_command_line(const char* command_line) {
    sys_strncpy(transient_command_line, command_line, TRANSIENT_CMDLINE_MAX - 1);
    transient_command_line[TRANSIENT_CMDLINE_MAX - 1] = '\0';
}

static void transient_run_cached(const char* command_line) {
    transient_cache_t* cache = transient_cache;

    transient_set_command_line(command_line);
    loaded_entry_address = TRANSIENT_LOAD_ADDR;
    loaded_byte_count = cache->file_size;
    has_loaded_entry = 1;
    trace_puts("Running cached ");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');
    system_run_program(TRANSIENT_LOAD_ADDR);
}

static void transient_update_cache(const char* filename, unsigned int file_size) {
    transient_cache_t* cache = transient_cache;

    sys_strncpy(cache->filename, filename, sizeof(cache->filename) - 1);
    cache->filename[sizeof(cache->filename) - 1] = '\0';
    cache->file_size = file_size;
    cache->valid = 1;
}

static void transient_invalidate_cache(void) {
    transient_cache_t* cache = transient_cache;

    cache->valid = 0;
}

static fat_status_t command_cache_refresh(void) {
    unsigned int count = 0;
    unsigned int i;
    fat_status_t status;

    command_cache_valid = 0;
    command_cache_count = 0;
    command_cache_full = 0;
    transient_invalidate_cache();

    status = fat_list_files(command_cache, COMMAND_CACHE_MAX, &count);
    if (status != FAT_OK) {
        return status;
    }

    command_cache_full = (count == COMMAND_CACHE_MAX) ? 1 : 0;

    for (i = 0; i < count; i++) {
        if (command_cache[i].is_dir || !command_cache[i].is_valid) {
            continue;
        }
        if (!filename_has_com_extension(command_cache[i].filename)) {
            continue;
        }

        if (command_cache_count != i) {
            command_cache[command_cache_count] = command_cache[i];
        }
        command_cache_count++;
    }

    command_cache_valid = 1;
    return FAT_OK;
}

static fat_status_t command_cache_find(const char* filename, fat_dirent_t* entry) {
    unsigned int i;
    fat_status_t status;

    if (!command_cache_valid) {
        status = command_cache_refresh();
        if (status != FAT_OK) {
            return status;
        }
    }

    for (i = 0; i < command_cache_count; i++) {
        if (ascii_name_equals(command_cache[i].filename, filename)) {
            *entry = command_cache[i];
            return FAT_OK;
        }
    }

    return fat_find_file(filename, entry);
}

static void command_cache_invalidate(void) {
    command_cache_valid = 0;
    command_cache_count = 0;
    command_cache_full = 0;
}

static unsigned char build_transient_filename(const char* command, char* filename, unsigned int max_len) {
    unsigned int i = 0;

    if (max_len < 13 || command[0] == '\0') {
        return 0;
    }

    while (command[i] != '\0') {
        if (command[i] == '.' || i >= 8) {
            return 0;
        }
        filename[i] = sys_ascii_upper_char(command[i]);
        i++;
    }

    filename[i++] = '.';
    filename[i++] = 'C';
    filename[i++] = 'O';
    filename[i++] = 'M';
    filename[i] = '\0';
    return 1;
}

static unsigned char try_transient_command(const char* command_line, const char* command) {
    char filename[13];
    fat_status_t status;
    unsigned int bytes_read;

    if (!build_transient_filename(command, filename, sizeof(filename))) {
        return 0;
    }

    if (transient_cache_matches(filename)) {
        transient_run_cached(command_line);
        return 1;
    }

    status = command_cache_find(filename, &media_file_entry);
    if (status == FAT_ERR_NOTFOUND) {
        return 0;
    }
    if (status != FAT_OK) {
        console_puts("Transient FAT: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return 1;
    }
    if (media_file_entry.file_size > TRANSIENT_MAX_BYTES) {
        console_puts(filename);
        console_puts(" too large\n");
        return 1;
    }

    trace_puts("Loading ");
    trace_puts(filename);
    trace_puts(" to $");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');

    status = fat_read_file_bytes(&media_file_entry,
                                 0,
                                 (unsigned char*)TRANSIENT_LOAD_ADDR,
                                 (unsigned int)media_file_entry.file_size,
                                 &bytes_read);
    if (status != FAT_OK) {
        console_puts("Transient load: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return 1;
    }

    loaded_entry_address = TRANSIENT_LOAD_ADDR;
    loaded_byte_count = bytes_read;
    has_loaded_entry = 1;
    transient_set_command_line(command_line);
    transient_update_cache(filename, bytes_read);

    trace_puts("Running ");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');
    system_run_program(TRANSIENT_LOAD_ADDR);
    return 1;
}

unsigned char commands_boot_system(void) {
    return 0;
}

static void command_help(int argc, char* argv[]) {
    unsigned int i;

    (void)argc;
    (void)argv;

    for (i = 0; i < COMMAND_COUNT; i++) {
        console_puts(command_table[i].help);
        console_putc('\n');
    }

    console_puts("external: led lcd vera debug media sd bank\n");
}

static void command_console(int argc, char* argv[]) {
    unsigned char output;

    if (argc == 3 && sys_strcmp(argv[1], "out") == 0) {
        if (argv[2][0] == 's') {
            output = CONSOLE_OUTPUT_SERIAL;
        } else if (argv[2][0] == 'v') {
            output = CONSOLE_OUTPUT_VERA;
        } else if (argv[2][0] == 'b') {
            output = CONSOLE_OUTPUT_BOTH;
        } else {
            console_puts("Usage: console out <s|v|b>\n");
            return;
        }

        if (!console_set_output(output)) {
            console_puts("ERR: console\n");
            return;
        }

        console_puts("ok\n");
        return;
    }

    console_puts("Usage: console out <s|v|b>\n");
}

static void shell_print_dir_name(const char* filename) {
    unsigned int i = 0;
    unsigned int name_chars = 0;
    unsigned int ext_chars = 0;
    unsigned char in_ext = 0;
    char c;

    while (name_chars < 8) {
        c = filename[i];
        if (c == '\0' || c == '.') {
            break;
        }
        console_putc(c);
        i++;
        name_chars++;
    }

    while (name_chars < 8) {
        console_putc(' ');
        name_chars++;
    }

    if (filename[i] == '.') {
        i++;
        in_ext = 1;
    }

    while (ext_chars < 3) {
        c = in_ext ? filename[i] : '\0';
        if (c == '\0') {
            console_putc(' ');
        } else {
            console_putc(c);
            i++;
        }
        ext_chars++;
    }
}

static void command_dir(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int count = 0;
    unsigned int i;
    unsigned int printed = 0;

    (void)argv;

    if (argc != 1) {
        console_puts("Usage: dir\n");
        return;
    }

    status = fat_list_files(command_cache, SHELL_DIR_MAX, &count);
    command_cache_invalidate();
    transient_invalidate_cache();
    if (status != FAT_OK) {
        console_puts("DIR: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }

    console_puts("A: ");
    for (i = 0; i < count; i++) {
        if (!command_cache[i].is_valid || command_cache[i].is_dir) {
            continue;
        }

        shell_print_dir_name(command_cache[i].filename);
        printed++;
        if ((printed % SHELL_DIR_COLUMNS) == 0) {
            console_puts("\nA: ");
        } else {
            console_puts(" : ");
        }
    }

    if (printed == 0 || (printed % SHELL_DIR_COLUMNS) != 0) {
        console_putc('\n');
    }
    if (count == SHELL_DIR_MAX) {
        console_puts("<more>\n");
    }
}

static void command_load(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int max_bytes;
    unsigned int load_address = TRANSIENT_LOAD_ADDR;

    if (argc < 2 || argc > 3) {
        console_puts("Usage: load <filename> [addr]\n");
        return;
    }
    if (argc == 3 && !sys_parse_address_arg(argv[2], &load_address)) {
        console_puts("ERR: bad address\n");
        return;
    }

    status = fat_find_file(argv[1], &media_file_entry);
    if (status != FAT_OK) {
        console_puts("LOAD: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }

    trace_puts("Loading ");
    trace_puts(argv[1]);
    trace_puts(" to $");
    trace_put_hex16(load_address);
    trace_putc('\n');

    max_bytes = (media_file_entry.file_size > 0xFFFFUL) ? 0xFFFFU : (unsigned int)media_file_entry.file_size;
    status = fat_read_file_bytes(&media_file_entry, 0, (unsigned char*)load_address, max_bytes, &bytes_read);
    if (status != FAT_OK) {
        console_puts("LOAD: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }

    loaded_entry_address = load_address;
    loaded_byte_count = bytes_read;
    has_loaded_entry = 1;
    transient_invalidate_cache();

    trace_puts("Loaded ");
    trace_put_hex16(bytes_read);
    trace_puts(" bytes\n");
}

static void command_type(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int length;
    unsigned int i;

    if (argc != 2) {
        console_puts("Usage: type <filename>\n");
        return;
    }

    status = fat_find_file(argv[1], &media_file_entry);
    if (status != FAT_OK) {
        console_puts("TYPE: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }
    if (media_file_entry.is_dir) {
        console_puts("TYPE: is directory\n");
        return;
    }

    length = (media_file_entry.file_size > SHELL_TYPE_BUFFER_SIZE) ?
             SHELL_TYPE_BUFFER_SIZE : (unsigned int)media_file_entry.file_size;
    transient_invalidate_cache();
    status = fat_read_file_bytes(&media_file_entry, 0, shell_type_buffer, length, &bytes_read);
    if (status != FAT_OK) {
        console_puts("TYPE: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }

    for (i = 0; i < bytes_read; i++) {
        console_putc((char)shell_type_buffer[i]);
    }
    if (bytes_read > 0 && shell_type_buffer[bytes_read - 1] != '\n') {
        console_putc('\n');
    }
    if (media_file_entry.file_size > bytes_read) {
        console_puts("<truncated>\n");
    }
}

static void command_run(int argc, char* argv[]) {
    unsigned int address;

    if (argc > 2) {
        console_puts("Usage: run [addr]\n");
        return;
    }

    if (argc == 2) {
        if (!sys_parse_address_arg(argv[1], &address)) {
            console_puts("ERR: bad address\n");
            return;
        }
    } else {
        if (!has_loaded_entry) {
            console_puts("ERR: no loaded program\n");
            return;
        }
        address = loaded_entry_address;
    }

    trace_puts("Running ");
    trace_put_hex16(address);
    trace_putc('\n');
    system_run_program(address);
}

void commands_execute(const char* cmd) {
    char buffer[INPUT_BUFFER];
    char* argv[MAX_COMMAND_ARGS];
    int argc;
    unsigned int i;

    if (cmd[0] == '\0') {
        return;
    }

    sys_strncpy(buffer, cmd, INPUT_BUFFER - 1);
    buffer[INPUT_BUFFER - 1] = '\0';
    argc = sys_tokenize(buffer, argv, MAX_COMMAND_ARGS);
    if (argc == 0) {
        return;
    }

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (sys_strcmp(argv[0], command_table[i].name) == 0) {
            command_table[i].handler(argc, argv);
            return;
        }
    }

    if (try_transient_command(cmd, argv[0])) {
        return;
    }

    console_puts("Unknown command: ");
    console_puts(argv[0]);
    console_putc('\n');
}
