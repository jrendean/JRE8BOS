#include "commands.h"
#include "console.h"
#include "block_device.h"
#include "fat_read.h"
#include "fs_workspace.h"
#include "platform.h"
#include "transient.h"
#include "sys_util.h"
#include "sys_input.h"
#include "os.h"

#define INPUT_BUFFER 96
#define MAX_COMMAND_ARGS 20

#define TRANSIENT_MAX_BYTES TRANSIENT_MAX_SIZE

#if defined(DEBUGOUTPUT)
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
} command_entry_t;

typedef struct {
    const char* alias;
    const char* command;
} command_alias_t;

static void command_cd(int argc, char* argv[]);
static void command_media(int argc, char* argv[]);
static void command_status(int argc, char* argv[]);

static const command_entry_t command_table[] = {
    { "cd", command_cd },
    { "media", command_media },
    { "status", command_status },
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static const command_alias_t command_alias_table[] = {
    { "ls", "dir" },
    { "cat", "type" },
    { "rm", "del" },
};

#define COMMAND_ALIAS_COUNT (sizeof(command_alias_table) / sizeof(command_alias_table[0]))

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif

static fat_dirent_t media_file_entry;
static char transient_path[OS_PATH_MAX];

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

static unsigned char shell_last_status;

extern unsigned char os_transient_return_code;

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
        case FAT_ERR_DENIED:
            return "denied";
        case FAT_ERR_EXISTS:
            return "exists";
        case FAT_ERR_NOTEMPTY:
            return "notempty";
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

static unsigned char shell_name_equals(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (sys_ascii_upper_char(*a) != sys_ascii_upper_char(*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return (unsigned char)(*a == '\0' && *b == '\0');
}

static const char* shell_find_alias(const char* command) {
    unsigned int i;

    for (i = 0; i < COMMAND_ALIAS_COUNT; i++) {
        if (shell_name_equals(command, command_alias_table[i].alias)) {
            return command_alias_table[i].command;
        }
    }

    return 0;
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
    os_transient_return_code = 0;
    trace_puts("Running cached $");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');
    os_transient_cleanup();
    system_run_program(TRANSIENT_LOAD_ADDR);
    os_transient_cleanup();
    shell_last_status = os_transient_return_code;
}

static void transient_update_cache(const char* filename, unsigned int file_size) {
    transient_cache_t* cache = transient_cache;

    sys_strncpy(cache->filename, filename, sizeof(cache->filename) - 1);
    cache->filename[sizeof(cache->filename) - 1] = '\0';
    cache->file_size = file_size;
    cache->valid = 1;
}

static unsigned char build_transient_filename(const char* command, char* filename, unsigned int max_len) {
    unsigned int i = 0;
    unsigned char component_length = 0;

    if (!shell_uses_supported_drive(command)) {
        return 0;
    }
    command = shell_strip_current_drive(command);

    if (max_len < 5 || command[0] == '\0') {
        return 0;
    }

    while (command[i] != '\0') {
        if (i + 5 >= max_len || command[i] == '.') {
            return 0;
        }
        if (command[i] == '/' || command[i] == '\\') {
            if (component_length == 0) {
                return 0;
            }
            filename[i] = command[i];
            component_length = 0;
        } else {
            if (component_length >= 8) {
                return 0;
            }
            filename[i] = sys_ascii_upper_char(command[i]);
            component_length++;
        }
        i++;
    }

    if (component_length == 0) {
        return 0;
    }

    filename[i++] = '.';
    filename[i++] = 'C';
    filename[i++] = 'O';
    filename[i++] = 'M';
    filename[i] = '\0';
    return 1;
}

static unsigned char try_transient_command(const char* command_line, const char* command) {
    char filename[OS_PATH_MAX];
    fat_status_t status;
    unsigned int bytes_read;
    unsigned char cacheable = (unsigned char)!os->path_has_separator(command);

    if (!build_transient_filename(command, filename, sizeof(filename))) {
        return 0;
    }

    if (cacheable && transient_cache_matches(filename)) {
        transient_run_cached(command_line);
        return 1;
    }

    status = os_find_path(filename, &media_file_entry);
    if (status == FAT_ERR_NOTFOUND && cacheable) {
        sys_strcopy(transient_path, "OS/", sizeof(transient_path));
        sys_strcopy(transient_path + 3, filename, sizeof(transient_path) - 3);
        status = fat_find_path(transient_path, &media_file_entry);
    }
    if (status == FAT_ERR_NOTFOUND && cacheable) {
        sys_strcopy(transient_path, "DIAG/", sizeof(transient_path));
        sys_strcopy(transient_path + 5, filename, sizeof(transient_path) - 5);
        status = fat_find_path(transient_path, &media_file_entry);
    }
    if (status == FAT_ERR_NOTFOUND && cacheable) {
        sys_strcopy(transient_path, "UTILS/", sizeof(transient_path));
        sys_strcopy(transient_path + 6, filename, sizeof(transient_path) - 6);
        status = fat_find_path(transient_path, &media_file_entry);
    }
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

    /* Any load replaces (or may partially replace) the transient image. */
    transient_cache->valid = 0;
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

    transient_set_command_line(command_line);
    if (cacheable) {
        transient_update_cache(filename, bytes_read);
    }
    os_transient_return_code = 0;

    trace_puts("Running $");
    trace_put_hex16(TRANSIENT_LOAD_ADDR);
    trace_putc('\n');
    os_transient_cleanup();
    system_run_program(TRANSIENT_LOAD_ADDR);
    os_transient_cleanup();
    shell_last_status = os_transient_return_code;
    return 1;
}

static void command_status(int argc, char* argv[]) {
    (void)argv;

    if (argc != 1) {
        console_puts("status\n");
        shell_last_status = 1;
        return;
    }

    console_puts("status ");
    console_putc('$');
    console_put_hex8(shell_last_status);
    console_putc('\n');
}

static void command_media(int argc, char* argv[]) {
    fat_status_t status;
    transient_cache_t* cache = transient_cache;

    if (argc != 2 || !shell_name_equals(argv[1], "refresh")) {
        console_puts("media refresh\n");
        shell_last_status = 1;
        return;
    }

    fat_invalidate_media_info_cache();
    sys_input_preferences_invalidate();
    cache->valid = 0;
    (void)os_chdir("");
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        shell_print_fat_error("MEDIA", "backend", FAT_ERR_MEDIA);
        shell_last_status = 1;
        return;
    }
    if (block_device_init() != BD_OK) {
        shell_print_fat_error("MEDIA", "block", FAT_ERR_MEDIA);
        shell_last_status = 1;
        return;
    }
    fs_mount_workspace_enter();
    status = fat_init();
    fs_mount_workspace_leave();
    if (status != FAT_OK) {
        shell_print_fat_error("MEDIA", "fat", status);
        shell_last_status = 1;
        return;
    }

    console_puts("ok\n");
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
        console_puts("cd [dir]\n");
        shell_last_status = 1;
        return;
    }
    if (argc == 1) {
        shell_print_cwd();
        return;
    }

    if (!shell_uses_supported_drive(argv[1])) {
        console_puts("CD: drive\n");
        shell_last_status = 1;
        return;
    }

    status = os_chdir(argv[1]);
    if (status != FAT_OK) {
        shell_print_fat_error("CD", argv[1], status);
        shell_last_status = 1;
        return;
    }

    /* Bare cache keys do not include the current directory or PATH location. */
    transient_cache->valid = 0;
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

    {
        const char* alias_command = shell_find_alias(argv[0]);
        if (alias_command != 0 && try_transient_command(cmd, alias_command)) {
            return;
        }
    }

    if (try_transient_command(cmd, argv[0])) {
        return;
    }

    console_puts("Unknown: ");
    console_puts(argv[0]);
    console_putc('\n');
    shell_last_status = 1;
}
