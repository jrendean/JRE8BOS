#include "commands.h"
#include "console.h"
#include "block_device.h"
#include "fat_read.h"
#include "platform.h"
#include "transient.h"
#include "sys_util.h"
#include "os.h"

#define INPUT_BUFFER 96
#define MAX_COMMAND_ARGS 20
#define COMMAND_CACHE_MAX 12
#define SHELL_DIR_MAX COMMAND_CACHE_MAX
#define SHELL_TYPE_BUFFER_SIZE 64
#define SHELL_DIR_COLUMNS 3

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
static void command_cd(int argc, char* argv[]);
static void command_pwd(int argc, char* argv[]);
static void command_dir(int argc, char* argv[]);
static void command_load(int argc, char* argv[]);
static void command_type(int argc, char* argv[]);
static void command_run(int argc, char* argv[]);
static void command_console(int argc, char* argv[]);
static void command_status(int argc, char* argv[]);

static const command_entry_t command_table[] = {
    { "help", command_help, "help" },
    { "console", command_console, "console out s|v|b" },
    { "cd", command_cd, "cd [dir]" },
    { "pwd", command_pwd, "pwd" },
    { "dir", command_dir, "dir [A:][DIR|PATTERN]" },
    { "load", command_load, "load file [addr]" },
    { "type", command_type, "type file" },
    { "run", command_run, "run [addr]" },
    { "status", command_status, "status" },
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static unsigned int loaded_entry_address;
static unsigned int loaded_byte_count;
static unsigned char has_loaded_entry;
static fat_dirent_t media_file_entry;
static unsigned char shell_last_status;

extern unsigned char os_transient_return_code;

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

static void shell_print_fat_error(const char* command, const char* target, fat_status_t status) {
    console_puts(command);
    console_puts(": ");
    if (target != 0 && target[0] != '\0') {
        console_puts(target);
        console_putc(' ');
    }
    console_puts(fat_status_text(status));
    console_putc('\n');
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

static unsigned char shell_name_equals(const char* a, const char* b) {
    return ascii_name_equals(a, b);
}

static const char* shell_strip_current_drive(const char* path) {
    if (path[0] != '\0' && path[1] == ':' && sys_ascii_upper_char(path[0]) == 'A') {
        return path + 2;
    }

    return path;
}

static unsigned char shell_uses_supported_drive(const char* path) {
    return (unsigned char)(path[1] != ':' || sys_ascii_upper_char(path[0]) == 'A');
}

static unsigned char shell_split_dir_pattern(const char* arg,
                                             char* dirname,
                                             unsigned int dirname_max,
                                             char* pattern,
                                             unsigned int pattern_max) {
    const char* path;
    const char* scan;
    const char* last_sep = 0;
    unsigned int len = 0;

    if (dirname_max == 0 || pattern_max == 0) {
        return 0;
    }

    dirname[0] = '\0';
    sys_strcopy(pattern, "*", pattern_max);
    if (arg == 0 || arg[0] == '\0') {
        return 1;
    }
    if (!shell_uses_supported_drive(arg)) {
        return 0;
    }

    path = shell_strip_current_drive(arg);
    if (!sys_has_wildcard(path)) {
        if (sys_strlen(path) >= dirname_max) {
            return 0;
        }
        sys_strcopy(dirname, path, dirname_max);
        return 1;
    }

    scan = path;
    while (*scan != '\0') {
        if (*scan == '/' || *scan == '\\') {
            last_sep = scan;
        }
        scan++;
    }

    if (last_sep == 0) {
        if (sys_strlen(path) >= pattern_max) {
            return 0;
        }
        sys_strcopy(pattern, path, pattern_max);
        return 1;
    }

    if (last_sep == path) {
        if (dirname_max < 2) {
            return 0;
        }
        dirname[0] = *last_sep;
        dirname[1] = '\0';
    } else while (path < last_sep) {
        if (len >= dirname_max - 1) {
            dirname[0] = '\0';
            return 0;
        }
        dirname[len++] = *path++;
        dirname[len] = '\0';
    }
    if (sys_strlen(last_sep + 1) >= pattern_max) {
        return 0;
    }
    sys_strcopy(pattern, last_sep + 1, pattern_max);

    return (unsigned char)(pattern[0] != '\0');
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
    os_transient_return_code = 0;
    trace_puts("Running cached $");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');
    system_run_program(TRANSIENT_LOAD_ADDR);
    shell_last_status = os_transient_return_code;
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

    return fat_find_path(filename, entry);
}

static void command_cache_invalidate(void) {
    command_cache_valid = 0;
    command_cache_count = 0;
    command_cache_full = 0;
}

static unsigned char build_transient_filename(const char* command, char* filename, unsigned int max_len) {
    unsigned int i = 0;

    if (!shell_uses_supported_drive(command)) {
        return 0;
    }
    command = shell_strip_current_drive(command);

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
        shell_print_fat_error("Transient", filename, status);
        shell_last_status = 1;
        return 1;
    }
    if (media_file_entry.file_size > TRANSIENT_MAX_BYTES) {
        console_puts(filename);
        console_puts(" too large\n");
        shell_last_status = 1;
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
        shell_print_fat_error("Transient", filename, status);
        shell_last_status = 1;
        return 1;
    }

    loaded_entry_address = TRANSIENT_LOAD_ADDR;
    loaded_byte_count = bytes_read;
    has_loaded_entry = 1;
    transient_set_command_line(command_line);
    transient_update_cache(filename, bytes_read);
    os_transient_return_code = 0;

    trace_puts("Running $");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');
    system_run_program(TRANSIENT_LOAD_ADDR);
    shell_last_status = os_transient_return_code;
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

    console_puts("external: led lcd vera debug sd bank cat label ls hexdump\n");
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
            shell_last_status = 1;
            return;
        }

        if (!console_set_output(output)) {
            console_puts("ERR: console\n");
            shell_last_status = 1;
            return;
        }

        console_puts("ok\n");
        return;
    }

    console_puts("Usage: console out <s|v|b>\n");
    shell_last_status = 1;
}

static void command_status(int argc, char* argv[]) {
    (void)argv;

    if (argc != 1) {
        console_puts("Usage: status\n");
        shell_last_status = 1;
        return;
    }

    console_puts("status ");
    console_putc('$');
    console_put_hex8(shell_last_status);
    console_putc('\n');
}

static void shell_print_cwd(void) {
    char cwd[OS_PATH_MAX];

    os_getcwd(cwd, sizeof(cwd));
    console_puts("A:\\");
    if (cwd[0] != '\0') {
        console_puts(cwd);
    }
    console_putc('\n');
}

static void command_cd(int argc, char* argv[]) {
    fat_status_t status;

    if (argc > 2) {
        console_puts("Usage: cd [dir]\n");
        shell_last_status = 1;
        return;
    }
    if (argc == 1) {
        shell_print_cwd();
        return;
    }

    if (!shell_uses_supported_drive(argv[1])) {
        console_puts("CD: bad drive\n");
        shell_last_status = 1;
        return;
    }

    status = os_chdir(argv[1]);
    if (status != FAT_OK) {
        shell_print_fat_error("CD", argv[1], status);
        shell_last_status = 1;
        return;
    }

    shell_print_cwd();
}

static void command_pwd(int argc, char* argv[]) {
    (void)argv;

    if (argc != 1) {
        console_puts("Usage: pwd\n");
        shell_last_status = 1;
        return;
    }

    shell_print_cwd();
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

static void shell_print_file_attrs(unsigned char attributes) {
    console_putc((attributes & FAT_ATTR_READ_ONLY) ? 'R' : '-');
    console_putc((attributes & FAT_ATTR_HIDDEN) ? 'H' : '-');
    console_putc((attributes & FAT_ATTR_SYSTEM) ? 'S' : '-');
    console_putc((attributes & FAT_ATTR_DIRECTORY) ? 'D' : '-');
    console_putc((attributes & FAT_ATTR_ARCHIVE) ? 'A' : '-');
}

static void command_dir(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int printed = 0;
    unsigned char found;
    os_file_info_t info;
    char dirname[OS_PATH_MAX];
    char pattern[FAT_MAX_FILENAME];
    const char* arg = "";

    if (argc > 2) {
        console_puts("Usage: dir [A:][DIR|PATTERN]\n");
        shell_last_status = 1;
        return;
    }
    if (argc == 2) {
        arg = argv[1];
    }
    if (!shell_split_dir_pattern(arg, dirname, sizeof(dirname), pattern, sizeof(pattern))) {
        console_puts("DIR: bad path\n");
        shell_last_status = 1;
        return;
    }

    command_cache_invalidate();
    transient_invalidate_cache();
    status = os->dir_open(dirname);
    if (status != FAT_OK) {
        shell_print_fat_error("DIR", dirname, status);
        shell_last_status = 1;
        return;
    }

    console_puts("A: ");
    while (1) {
        status = os->dir_read(&info, &found);
        if (status != FAT_OK) {
            console_putc('\n');
            os->dir_close();
            shell_print_fat_error("DIR", dirname, status);
            shell_last_status = 1;
            return;
        }
        if (!found) {
            break;
        }
        if (!sys_wildcard_match(pattern, info.filename)) {
            continue;
        }

        shell_print_dir_name(info.filename);
        console_putc(' ');
        shell_print_file_attrs(info.attributes);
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
    os->dir_close();
}

static void command_load(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int max_bytes;
    unsigned int load_address = TRANSIENT_LOAD_ADDR;
    const char* filename;

    if (argc < 2 || argc > 3) {
        console_puts("Usage: load <filename> [addr]\n");
        shell_last_status = 1;
        return;
    }
    if (!shell_uses_supported_drive(argv[1])) {
        console_puts("LOAD: bad drive\n");
        shell_last_status = 1;
        return;
    }
    filename = shell_strip_current_drive(argv[1]);
    if (argc == 3 && !sys_parse_address_arg(argv[2], &load_address)) {
        console_puts("ERR: bad address\n");
        shell_last_status = 1;
        return;
    }

    status = os_find_path(filename, &media_file_entry);
    if (status != FAT_OK) {
        shell_print_fat_error("LOAD", filename, status);
        shell_last_status = 1;
        return;
    }
    if (media_file_entry.is_dir) {
        console_puts("LOAD: ");
        console_puts(filename);
        console_puts(" is directory\n");
        shell_last_status = 1;
        return;
    }

    trace_puts("Loading ");
    trace_puts(filename);
    trace_puts(" to $");
    trace_put_hex16(load_address);
    trace_putc('\n');

    max_bytes = (media_file_entry.file_size > 0xFFFFUL) ? 0xFFFFU : (unsigned int)media_file_entry.file_size;
    status = fat_read_file_bytes(&media_file_entry, 0, (unsigned char*)load_address, max_bytes, &bytes_read);
    if (status != FAT_OK) {
        shell_print_fat_error("LOAD", filename, status);
        shell_last_status = 1;
        return;
    }

    loaded_entry_address = load_address;
    loaded_byte_count = bytes_read;
    has_loaded_entry = 1;
    transient_invalidate_cache();

    trace_puts("Loaded $");
    trace_put_hex16(bytes_read);
    trace_puts(" bytes\n");
}

static void command_type(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int length;
    unsigned int i;
    const char* filename;

    if (argc != 2) {
        console_puts("Usage: type <filename>\n");
        shell_last_status = 1;
        return;
    }
    if (!shell_uses_supported_drive(argv[1])) {
        console_puts("TYPE: bad drive\n");
        shell_last_status = 1;
        return;
    }
    filename = shell_strip_current_drive(argv[1]);

    status = os_find_path(filename, &media_file_entry);
    if (status != FAT_OK) {
        shell_print_fat_error("TYPE", filename, status);
        shell_last_status = 1;
        return;
    }
    if (media_file_entry.is_dir) {
        console_puts("TYPE: ");
        console_puts(filename);
        console_puts(" is directory\n");
        shell_last_status = 1;
        return;
    }

    length = (media_file_entry.file_size > SHELL_TYPE_BUFFER_SIZE) ?
             SHELL_TYPE_BUFFER_SIZE : (unsigned int)media_file_entry.file_size;
    transient_invalidate_cache();
    status = fat_read_file_bytes(&media_file_entry, 0, shell_type_buffer, length, &bytes_read);
    if (status != FAT_OK) {
        shell_print_fat_error("TYPE", filename, status);
        shell_last_status = 1;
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
        shell_last_status = 1;
        return;
    }

    if (argc == 2) {
        if (!sys_parse_address_arg(argv[1], &address)) {
            console_puts("ERR: bad address\n");
            shell_last_status = 1;
            return;
        }
    } else {
        if (!has_loaded_entry) {
            console_puts("ERR: no loaded program\n");
            shell_last_status = 1;
            return;
        }
        address = loaded_entry_address;
    }

    trace_puts("Running $");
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

    if (!shell_name_equals(argv[0], "status")) {
        shell_last_status = 0;
    }

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (shell_name_equals(argv[0], command_table[i].name)) {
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
    shell_last_status = 1;
}
