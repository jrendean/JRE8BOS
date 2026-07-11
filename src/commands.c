#include "commands.h"
#include "console.h"
#include "bios.h"
#include "block_device.h"
#include "fat_read.h"
#include "transient.h"
#include <string.h>

#define INPUT_BUFFER 96
#define MAX_COMMAND_ARGS 20

#if defined(_Z80)
#define MEDIA_DEFAULT_LOAD_ADDR 0x9000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_VERA_SD
#define TRANSIENT_LOAD_ADDR 0xC000
#define TRANSIENT_MAX_BYTES 0x1800
#elif defined(_6502)
#define MEDIA_DEFAULT_LOAD_ADDR 0x3000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_VERA_SD
#define TRANSIENT_LOAD_ADDR 0x6000
#define TRANSIENT_MAX_BYTES 0x2000
#else
#define MEDIA_DEFAULT_LOAD_ADDR 0x8000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_SD_SPI
#define TRANSIENT_LOAD_ADDR 0xA000
#define TRANSIENT_MAX_BYTES 0x1000
#endif

#if defined(SYSTEM_IMAGE)
#define COMMAND_CACHE_MAX 12
#define SHELL_DIR_MAX COMMAND_CACHE_MAX
#define SHELL_TYPE_BUFFER_SIZE 64
#define SHELL_DIR_COLUMNS 4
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

static const char* fat_status_text(fat_status_t status);
#if !defined(SYSTEM_IMAGE)
static void command_boot(int argc, char* argv[]);
static void command_vtest(int argc, char* argv[]);
#endif
#if defined(SYSTEM_IMAGE)
static void command_help(int argc, char* argv[]);
static void command_dir(int argc, char* argv[]);
static void command_load(int argc, char* argv[]);
static void command_type(int argc, char* argv[]);
#endif
static void command_run(int argc, char* argv[]);
#if !defined(SYSTEM_IMAGE)
static void command_media(int argc, char* argv[]);
#endif

static const command_entry_t command_table[] = {
#if !defined(SYSTEM_IMAGE)
    { "boot", command_boot, "boot - load and run SYS.BIN" },
#endif
#if defined(SYSTEM_IMAGE)
    { "help", command_help, "help - list commands" },
    { "dir", command_dir, "dir - list files" },
    { "load", command_load, "load <filename> [addr]" },
    { "type", command_type, "type <filename>" },
#endif
#if !defined(SYSTEM_IMAGE)
    { "media", command_media, "media <init|load>" },
    { "vtest", command_vtest, "vtest - VERA register readback" },
#endif
    { "run", command_run, "run [addr]" },
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static unsigned int loaded_entry_address;
static unsigned int loaded_byte_count;
static unsigned char has_loaded_entry;
static fat_dirent_t media_file_entry;
#if !defined(SYSTEM_IMAGE)
static unsigned char media_ready;
static block_device_backend_t media_backend = MEDIA_DEFAULT_BACKEND;
static unsigned char media_sector_buffer[BLOCK_SIZE];
static fat_dirent_t media_dir_entries[8];
#endif
static const char* current_command_line;

#if defined(SYSTEM_IMAGE)
static fat_dirent_t command_cache[COMMAND_CACHE_MAX];
static unsigned char shell_type_buffer[SHELL_TYPE_BUFFER_SIZE];
static unsigned int command_cache_count;
static unsigned char command_cache_valid;
static unsigned char command_cache_full;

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
    strncpy(transient_command_line, command_line, TRANSIENT_CMDLINE_MAX - 1);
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
    bios_run_program(TRANSIENT_LOAD_ADDR);
}

static void transient_update_cache(const char* filename, unsigned int file_size) {
    transient_cache_t* cache = transient_cache;

    strncpy(cache->filename, filename, sizeof(cache->filename) - 1);
    cache->filename[sizeof(cache->filename) - 1] = '\0';
    cache->file_size = file_size;
    cache->valid = 1;
}

static void transient_invalidate_cache(void) {
    transient_cache_t* cache = transient_cache;

    cache->valid = 0;
}
#endif

static int tokenize_command(char* cmd, char* argv[], int max_args) {
    int argc = 0;

    while (*cmd != '\0' && argc < max_args) {
        while (*cmd == ' ' || *cmd == '\t') {
            cmd++;
        }

        if (*cmd == '\0') {
            break;
        }

        argv[argc++] = cmd;

        while (*cmd != '\0' && *cmd != ' ' && *cmd != '\t') {
            cmd++;
        }

        if (*cmd != '\0') {
            *cmd++ = '\0';
        }
    }

    return argc;
}

#if defined(SYSTEM_IMAGE)
static char ascii_upper_char(char c) {
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }

    return c;
}

static unsigned char ascii_name_equals(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (ascii_upper_char(*a) != ascii_upper_char(*b)) {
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
            return (unsigned char)(ascii_upper_char(filename[i + 1]) == 'C' &&
                                   ascii_upper_char(filename[i + 2]) == 'O' &&
                                   ascii_upper_char(filename[i + 3]) == 'M' &&
                                   filename[i + 4] == '\0');
        }
        i++;
    }

    return 0;
}

static fat_status_t command_cache_refresh(void) {
    unsigned int count = 0;
    unsigned int i;
    fat_status_t status;

    command_cache_valid = 0;
    command_cache_count = 0;
    command_cache_full = 0;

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
        filename[i] = ascii_upper_char(command[i]);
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
    bios_run_program(TRANSIENT_LOAD_ADDR);
    return 1;
}
#endif

static int hex_digit_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

static int parse_address_arg(const char* s, unsigned int* value) {
    unsigned int result = 0;
    int digits = 0;

    while (*s != '\0') {
        int digit = hex_digit_value(*s++);

        if (digit < 0) {
            return 0;
        }

        result = (unsigned int)((result << 4) | (unsigned int)digit);
        digits++;
        if (digits > 4) {
            return 0;
        }
    }

    if (digits == 0) {
        return 0;
    }

    *value = result;
    return 1;
}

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

#if !defined(SYSTEM_IMAGE)
static const char* block_backend_name(block_device_backend_t backend) {
    switch (backend) {
        case BLOCK_DEVICE_BACKEND_SD_SPI:
            return "gpio";
        case BLOCK_DEVICE_BACKEND_VERA_SD:
            return "vera";
    }

    return "unknown";
}

static unsigned char parse_block_backend_arg(const char* s, block_device_backend_t* backend) {
    if (strcmp(s, "gpio") == 0) {
        *backend = BLOCK_DEVICE_BACKEND_SD_SPI;
        return 1;
    }

    if (strcmp(s, "vera") == 0) {
        *backend = BLOCK_DEVICE_BACKEND_VERA_SD;
        return 1;
    }

    return 0;
}

static fat_status_t fat_status_from_block_status(block_device_status_t status) {
    switch (status) {
        case BD_OK:
            return FAT_OK;
        case BD_ERR_MEDIA:
            return FAT_ERR_MEDIA;
        case BD_ERR_TIMEOUT:
            return FAT_ERR_READ;
        case BD_ERR_IO:
        default:
            return FAT_ERR_READ;
    }
}

#define MEDIA_PREPARE_ATTEMPTS 3

static fat_status_t media_prepare_fat(block_device_backend_t backend) {
    block_device_status_t bd_status;
    fat_status_t fat_status = FAT_ERR_READ;
    unsigned char attempt;

    if (!block_device_set_backend(backend)) {
        return FAT_ERR_MEDIA;
    }

    for (attempt = 0; attempt < MEDIA_PREPARE_ATTEMPTS; attempt++) {
        bd_status = block_device_init();
        if (bd_status != BD_OK) {
            fat_status = fat_status_from_block_status(bd_status);
            continue;
        }

        fat_status = fat_init();
        if (fat_status == FAT_OK) {
            return FAT_OK;
        }
    }

    return fat_status;
}

static void media_print_sector_sample(block_device_backend_t backend, unsigned int lba) {
    block_device_status_t bd_status;
    unsigned int i;

    if (!block_device_set_backend(backend)) {
        console_puts("S:d\n");
        return;
    }

    bd_status = block_device_init();
    if (bd_status != BD_OK) {
        console_puts("S:i ");
        console_put_hex8((unsigned char)bd_status);
        console_putc('\n');
        return;
    }

    bd_status = block_device_read(lba, media_sector_buffer);
    if (bd_status != BD_OK) {
        console_puts("S:r ");
        console_put_hex8((unsigned char)bd_status);
        console_putc('\n');
        return;
    }

    console_putc('S');
    console_put_hex16(lba);
    console_puts(" s=");
    console_put_hex8(media_sector_buffer[510]);
    console_put_hex8(media_sector_buffer[511]);
    console_putc('\n');

    for (i = 0x01C0; i < 0x0200; i++) {
        if ((i & 0x0F) == 0) {
            console_put_hex16(i);
            console_putc(':');
        }
        console_putc(' ');
        console_put_hex8(media_sector_buffer[i]);
        if ((i & 0x0F) == 0x0F) {
            console_putc('\n');
        }
    }
}

static void media_print_dir(void) {
    fat_status_t status;
    unsigned int count = 0;
    unsigned int i;

    status = fat_list_files(media_dir_entries,
                            sizeof(media_dir_entries) / sizeof(media_dir_entries[0]),
                            &count);
    if (status != FAT_OK) {
        console_puts("DIR: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }

    console_puts("Files:\n");
    for (i = 0; i < count; i++) {
        if (!media_dir_entries[i].is_valid || media_dir_entries[i].is_dir) {
            continue;
        }
        console_puts("  ");
        console_puts(media_dir_entries[i].filename);
        console_putc(' ');
        console_put_hex16((unsigned int)media_dir_entries[i].file_size);
        console_putc('\n');
    }
    if (count == sizeof(media_dir_entries) / sizeof(media_dir_entries[0])) {
        console_puts("<more>\n");
    }
}
#endif

#if !defined(SYSTEM_IMAGE)
static fat_status_t boot_find_file(const char** filename) {
    fat_status_t status;

    status = fat_find_file("SYS.BIN", &media_file_entry);
    if (status == FAT_OK) {
        *filename = "SYS.BIN";
        return FAT_OK;
    }
    if (status != FAT_ERR_NOTFOUND) {
        return status;
    }

    status = fat_find_file("SYSTEM.BIN", &media_file_entry);
    if (status == FAT_OK) {
        *filename = "SYSTEM.BIN";
        return FAT_OK;
    }

    return status;
}

unsigned char commands_boot_system(void) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int max_bytes;
    const char* filename = 0;

    trace_puts("Boot ");
    trace_puts(block_backend_name(MEDIA_DEFAULT_BACKEND));
    trace_puts(": init\n");

    status = media_prepare_fat(MEDIA_DEFAULT_BACKEND);
    if (status != FAT_OK) {
        media_ready = 0;
        console_puts("Boot FAT: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return 0;
    }

    media_backend = MEDIA_DEFAULT_BACKEND;
    media_ready = 1;

    status = boot_find_file(&filename);
    if (status != FAT_OK) {
        console_puts("Boot file: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return 0;
    }

    trace_puts("Loading ");
    trace_puts(filename);
    trace_puts(" to $");
    trace_put_hex16(MEDIA_DEFAULT_LOAD_ADDR);
    trace_putc('\n');

    loaded_entry_address = MEDIA_DEFAULT_LOAD_ADDR;
    loaded_byte_count = 0;
    has_loaded_entry = 1;
    max_bytes = (media_file_entry.file_size > 0xFFFFUL) ? 0xFFFFU : (unsigned int)media_file_entry.file_size;

    status = fat_read_file_bytes(&media_file_entry, 0, (unsigned char*)MEDIA_DEFAULT_LOAD_ADDR, max_bytes, &bytes_read);
    if (status != FAT_OK) {
        media_ready = 0;
        loaded_byte_count = 0;
        console_puts("Boot load: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return 0;
    }

    loaded_byte_count = bytes_read;
    trace_puts("Loaded ");
    trace_put_hex16(bytes_read);
    trace_puts(" bytes\n");
    trace_puts("Running ");
    trace_put_hex16(MEDIA_DEFAULT_LOAD_ADDR);
    trace_putc('\n');

    bios_run_program(MEDIA_DEFAULT_LOAD_ADDR);
    return 1;
}
#else
unsigned char commands_boot_system(void) {
    return 0;
}
#endif

#if defined(SYSTEM_IMAGE)
static void command_help(int argc, char* argv[]) {
    unsigned int i;

    (void)argc;
    (void)argv;

    for (i = 0; i < COMMAND_COUNT; i++) {
        console_puts(command_table[i].help);
        console_putc('\n');
    }

    console_puts("external: led lcd vera debug media sd\n");
    console_puts("debug <dump|fill|write|reg|loadhex|help> ...\n");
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
    if (argc == 3 && !parse_address_arg(argv[2], &load_address)) {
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
#endif

#if !defined(SYSTEM_IMAGE)
static void command_boot(int argc, char* argv[]) {
    (void)argv;

    if (argc != 1) {
        console_puts("Usage: boot\n");
        return;
    }

    (void)commands_boot_system();
}

static void vtest_register(unsigned char reg, unsigned char value, unsigned char* ok) {
    unsigned char old_value;
    unsigned char read_value;

    old_value = bios_vera_read_reg(reg);
    bios_vera_write_reg(reg, value);
    read_value = bios_vera_read_reg(reg);
    bios_vera_write_reg(reg, old_value);

    console_puts("r");
    console_put_hex8(reg);
    console_puts(" w");
    console_put_hex8(value);
    console_puts(" r");
    console_put_hex8(read_value);
    if (read_value == value) {
        console_puts(" ok\n");
    } else {
        console_puts(" FAIL\n");
        *ok = 0;
    }
}

static void command_vtest(int argc, char* argv[]) {
    unsigned char ok = 1;

    (void)argv;
    if (argc != 1) {
        console_puts("Usage: vtest\n");
        return;
    }

    console_puts("VERA regs\n");
    vtest_register(0x00, 0x12, &ok);
    vtest_register(0x01, 0x34, &ok);
    vtest_register(0x02, 0x10, &ok);
    console_puts(ok ? "VERA ok\n" : "VERA FAIL\n");
}
#endif

static void command_run(int argc, char* argv[]) {
    unsigned int address;

    if (argc > 2) {
        console_puts("Usage: run [addr]\n");
        return;
    }

    if (argc == 2) {
        if (!parse_address_arg(argv[1], &address)) {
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
    bios_run_program(address);
}

#if !defined(SYSTEM_IMAGE)
static void command_media(int argc, char* argv[]) {
    fat_status_t status;
    unsigned int i;
    block_device_backend_t backend;
#if defined(_FATDIAG)
    fat_diag_t diag;
#endif

    if (argc < 2) {
        console_puts("Usage: media <init|dir|sector|load> ...\n");
        return;
    }

    if (strcmp(argv[1], "init") == 0) {
        backend = media_backend;
        if (argc > 3) {
            console_puts("Usage: media init [gpio|vera]\n");
            return;
        }
        if (argc == 3 && !parse_block_backend_arg(argv[2], &backend)) {
            console_puts("ERR: expected gpio or vera\n");
            return;
        }

        status = media_prepare_fat(backend);
        if (status == FAT_OK) {
            media_backend = backend;
        }
        media_ready = (status == FAT_OK) ? 1 : 0;
#if defined(SYSTEM_IMAGE)
        transient_invalidate_cache();
        if (status == FAT_OK) {
            (void)command_cache_refresh();
        } else {
            command_cache_invalidate();
        }
#endif
        console_puts("FAT ");
        console_puts(block_backend_name(backend));
        console_puts(" init: ");
        console_puts(fat_status_text(status));
        console_putc('\n');

#if defined(_FATDIAG)
        fat_get_diag(&diag);
        console_puts("FAT diag src=");
        console_put_hex8(diag.source);
        console_puts(" ptype=");
        console_put_hex8(diag.partition_type);
        console_puts(" plba=");
        console_put_hex16(diag.partition_lba);
        console_puts(" root=");
        console_put_hex16(diag.root_sector);
        console_puts(" data=");
        console_put_hex16(diag.data_sector);
        console_puts(" spc=");
        console_put_hex8(diag.sectors_per_cluster);
        console_puts(" nf=");
        console_put_hex8(diag.num_fats);
        console_putc('\n');
#endif
        return;
    }

    if (strcmp(argv[1], "sector") == 0) {
        unsigned char arg_index = 2;
        unsigned int lba = 0;

        backend = media_backend;
        if (argc > arg_index && parse_block_backend_arg(argv[arg_index], &backend)) {
            arg_index++;
        }
        if (argc > arg_index) {
            if (!parse_address_arg(argv[arg_index], &lba)) {
                console_puts("ERR:L\n");
                return;
            }
            arg_index++;
        }
        if (argc != arg_index) {
            console_puts("Usage: media sector [d] [l]\n");
            return;
        }

        media_print_sector_sample(backend, lba);
        return;
    }

#if !defined(SYSTEM_IMAGE)
    if (!media_ready) {
        console_puts("ERR: run media init first\n");
        return;
    }
#endif

    if (strcmp(argv[1], "dir") == 0) {
        if (argc != 2) {
            console_puts("Usage: media dir\n");
            return;
        }

        media_print_dir();
        return;
    }

    if (strcmp(argv[1], "load") == 0) {
        unsigned int bytes_read;
        unsigned int max_bytes;
#if defined(SYSTEM_IMAGE)
        unsigned int load_address = TRANSIENT_LOAD_ADDR;
#else
        unsigned int load_address = MEDIA_DEFAULT_LOAD_ADDR;
#endif
        unsigned char saw_address = 0;

        if (argc < 3 || argc > 4) {
            console_puts("Usage: media load <filename> [addr]\n");
            return;
        }

        for (i = 3; i < (unsigned int)argc; i++) {
            if (saw_address) {
                console_puts("ERR: only one load address allowed\n");
                return;
            }
            if (parse_address_arg(argv[i], &load_address)) {
                saw_address = 1;
                continue;
            }

            console_puts("ERR: bad address\n");
            return;
        }

        status = fat_find_file(argv[2], &media_file_entry);
        if (status != FAT_OK) {
            if (status != FAT_ERR_NOTFOUND) {
                media_ready = 0;
            }
            console_puts("Load: ");
            console_puts(fat_status_text(status));
            console_putc('\n');
            return;
        }
        trace_puts("Loading ");
        trace_puts(argv[2]);
        trace_puts(" to $");
        trace_put_hex16(load_address);
        trace_putc('\n');
        loaded_entry_address = load_address;
        loaded_byte_count = 0;
        has_loaded_entry = 1;
        max_bytes = (media_file_entry.file_size > 0xFFFFUL) ? 0xFFFFU : (unsigned int)media_file_entry.file_size;
        status = fat_read_file_bytes(&media_file_entry, 0, (unsigned char*)load_address, max_bytes, &bytes_read);
        if (status != FAT_OK) {
            console_puts("Load: ");
            console_puts(fat_status_text(status));
            console_putc('\n');
            return;
        }
        loaded_byte_count = bytes_read;
#if defined(SYSTEM_IMAGE)
        transient_invalidate_cache();
#endif
        trace_puts("Loaded ");
        trace_put_hex16(bytes_read);
        trace_puts(" bytes\n");
        return;
    }

#if defined(SYSTEM_IMAGE)
    if (try_transient_command(current_command_line, "media")) {
        return;
    }
#endif
    console_puts("ERR: unknown media command\n");
}
#endif

void commands_execute(const char* cmd) {
    char buffer[INPUT_BUFFER];
    char* argv[MAX_COMMAND_ARGS];
    int argc;
    unsigned int i;

    if (cmd[0] == '\0') {
        return;
    }

    strncpy(buffer, cmd, INPUT_BUFFER - 1);
    buffer[INPUT_BUFFER - 1] = '\0';
    current_command_line = cmd;

    argc = tokenize_command(buffer, argv, MAX_COMMAND_ARGS);
    if (argc == 0) {
        return;
    }

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(argv[0], command_table[i].name) == 0) {
            command_table[i].handler(argc, argv);
            return;
        }
    }

#if defined(SYSTEM_IMAGE)
    if (try_transient_command(cmd, argv[0])) {
        return;
    }
#endif

    console_puts("Unknown command: ");
    console_puts(argv[0]);
    console_putc('\n');
}
