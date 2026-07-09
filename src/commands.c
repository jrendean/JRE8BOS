#include "commands.h"
#include "console.h"
#include "bios.h"
#include "platform.h"
#include "sd_spi.h"
#include "block_device.h"
#include "fat_read.h"
#include "driver_vera_sd.h"
#include "transient.h"
#include <string.h>

#define INPUT_BUFFER 96
#define MAX_COMMAND_ARGS 20
#define HEX_LINE_BUFFER 64
#if defined(SYSTEM_IMAGE) && !defined(SYSTEM_CORE_ONLY)
#define FULL_COMMANDS 1
#endif
#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif
#if defined(_Z80)
#define MEDIA_DEFAULT_LOAD_ADDR 0x9000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_VERA_SD
#define TRANSIENT_LOAD_ADDR 0xC000
#define TRANSIENT_MAX_BYTES 0x1800
#elif defined(_6502)
#define MEDIA_DEFAULT_LOAD_ADDR 0x3000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_SD_SPI
#define TRANSIENT_LOAD_ADDR 0x6000
#define TRANSIENT_MAX_BYTES 0x2000
#else
#define MEDIA_DEFAULT_LOAD_ADDR 0x8000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_SD_SPI
#define TRANSIENT_LOAD_ADDR 0xA000
#define TRANSIENT_MAX_BYTES 0x1000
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
#endif
#if defined(SYSTEM_IMAGE) || defined(FULL_COMMANDS)
static void command_help(int argc, char* argv[]);
#endif
#if defined(FULL_COMMANDS)
static void command_ver(int argc, char* argv[]);
static void command_dump(int argc, char* argv[]);
static void command_fill(int argc, char* argv[]);
static void command_lcd(int argc, char* argv[]);
static void command_vera(int argc, char* argv[]);
static void command_led(int argc, char* argv[]);
static void command_loadhex(int argc, char* argv[]);
static void command_reg(int argc, char* argv[]);
static void command_sd(int argc, char* argv[]);
#endif
static void command_run(int argc, char* argv[]);
static void command_media(int argc, char* argv[]);
#if defined(FULL_COMMANDS)
static void command_write(int argc, char* argv[]);
#endif

static const command_entry_t command_table[] = {
#if !defined(SYSTEM_IMAGE)
    { "boot", command_boot, "boot - load and run SYS.BIN" },
#endif
#if defined(FULL_COMMANDS)
    { "dump", command_dump, "dump <addr> [len]" },
    { "fill", command_fill, "fill <addr> <len> <byte>" },
#endif
#if defined(SYSTEM_IMAGE) || defined(FULL_COMMANDS)
    { "help", command_help, "help - list commands" },
#endif
#if defined(FULL_COMMANDS)
    { "lcd", command_lcd, "lcd <clear|echo|goto> ..." },
    { "led", command_led, "led <all|n> <on|off>" },
    { "loadhex", command_loadhex, "loadhex - Intel HEX" },
#endif
#if defined(FULL_COMMANDS)
    { "media", command_media, "media <init|label|dir|info|load|dump>" },
#else
    { "media", command_media, "media <init|load>" },
#endif
#if defined(FULL_COMMANDS)
    { "reg", command_reg, "reg - CPU registers" },
#endif
    { "run", command_run, "run [addr]" },
#if defined(FULL_COMMANDS)
    { "sd", command_sd, "sd [gpio|vera] [lba]" },
    { "vera", command_vera, "vera <clear|echo|goto> ..." },
    { "ver", command_ver, "ver - version" },
    { "write", command_write, "write <addr> <byte...>" },
#endif
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static unsigned int loaded_entry_address;
static unsigned int loaded_byte_count;
static unsigned char has_loaded_entry;
#if defined(FULL_COMMANDS)
static fat_dirent_t media_entries[FAT_MAX_FILES];
#endif
static fat_dirent_t media_file_entry;
#if defined(FULL_COMMANDS)
static char sd_command_volume_label[12];
static unsigned char sd_command_sector_buffer[512];
#endif
static unsigned char media_ready;
static block_device_backend_t media_backend = MEDIA_DEFAULT_BACKEND;
static const char* current_command_line;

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

    status = FAT_ERR_NOTFOUND;
#if defined(SYSTEM_IMAGE)
    status = fat_find_file_in_dir("APPS", filename, &media_file_entry);
#endif
    if (status == FAT_ERR_NOTFOUND) {
        status = fat_find_file(filename, &media_file_entry);
    }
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

    console_puts("Loading ");
    console_puts(filename);
    console_puts(" to $");
    console_put_hex16(TRANSIENT_LOAD_ADDR);
    console_putc('\n');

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
    strncpy(transient_command_line, command_line, TRANSIENT_CMDLINE_MAX - 1);
    transient_command_line[TRANSIENT_CMDLINE_MAX - 1] = '\0';

    console_puts("Running ");
    console_put_hex16(TRANSIENT_LOAD_ADDR);
    console_putc('\n');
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

#if defined(FULL_COMMANDS)
static int parse_hex_byte(const char* s, unsigned char* value) {
    int high = hex_digit_value(s[0]);
    int low = hex_digit_value(s[1]);

    if (high < 0 || low < 0) {
        return 0;
    }

    *value = (unsigned char)((high << 4) | low);
    return 1;
}

static int parse_hex_word(const char* s, unsigned int* value) {
    unsigned char high;
    unsigned char low;

    if (!parse_hex_byte(s, &high) || !parse_hex_byte(s + 2, &low)) {
        return 0;
    }

    *value = ((unsigned int)high << 8) | low;
    return 1;
}
#endif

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

#if defined(FULL_COMMANDS)
static int parse_hex_byte_arg(const char* s, unsigned char* value) {
    unsigned int parsed;

    if (!parse_address_arg(s, &parsed) || parsed > 0xFF) {
        return 0;
    }

    *value = (unsigned char)parsed;
    return 1;
}
#endif

#if defined(FULL_COMMANDS)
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
#endif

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

static fat_status_t media_prepare_fat(block_device_backend_t backend) {
    block_device_status_t bd_status;

    if (!block_device_set_backend(backend)) {
        return FAT_ERR_MEDIA;
    }

    bd_status = block_device_init();
    if (bd_status != BD_OK) {
        return fat_status_from_block_status(bd_status);
    }

    return fat_init();
}

#if defined(FULL_COMMANDS)
static void dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length) {
    unsigned int offset = 0;
    unsigned int i;
    unsigned int line_count;

    while (offset < length) {
        line_count = length - offset;
        if (line_count > 16) {
            line_count = 16;
        }

        console_put_hex16(address + offset);
        console_putc(':');
        for (i = 0; i < line_count; i++) {
            console_putc(' ');
            console_put_hex8(data[offset + i]);
        }
        for (i = line_count; i < 16; i++) {
            console_puts("   ");
        }

        console_puts("  |");
        for (i = 0; i < line_count; i++) {
            unsigned char ch = data[offset + i];
            if (ch >= 0x20 && ch <= 0x7E) {
                console_putc((char)ch);
            } else {
                console_putc('.');
            }
        }
        console_putc('|');
        console_putc('\n');
        offset += line_count;
    }
}
#endif

#if defined(FULL_COMMANDS)
static int parse_dec_u8_arg(const char* s, unsigned char* value) {
    unsigned int result = 0;

    if (*s == '\0') {
        return 0;
    }

    while (*s != '\0') {
        if (*s < '0' || *s > '9') {
            return 0;
        }

        result = (result * 10) + (unsigned int)(*s - '0');
        if (result > 255) {
            return 0;
        }
        s++;
    }

    *value = (unsigned char)result;
    return 1;
}
#endif

#if defined(FULL_COMMANDS)
static int load_intel_hex_line(const char* line, unsigned int* bytes_loaded) {
    unsigned char byte_count;
    unsigned int address;
    unsigned char record_type;
    unsigned char checksum;
    unsigned char sum;
    unsigned int i;

    if (line[0] == '\0') {
        return 0;
    }

    if (line[0] != ':') {
        console_puts("ERR: expected ':'\n");
        return -1;
    }

    if (!parse_hex_byte(line + 1, &byte_count) ||
        !parse_hex_word(line + 3, &address) ||
        !parse_hex_byte(line + 7, &record_type)) {
        console_puts("ERR: bad record header\n");
        return -1;
    }

    if (strlen(line) < (unsigned int)(11 + (byte_count * 2))) {
        console_puts("ERR: short record\n");
        return -1;
    }

    sum = byte_count;
    sum += (unsigned char)(address >> 8);
    sum += (unsigned char)address;
    sum += record_type;

    for (i = 0; i < byte_count; i++) {
        unsigned char data;

        if (!parse_hex_byte(line + 9 + (i * 2), &data)) {
            console_puts("ERR: bad data byte\n");
            return -1;
        }

        sum += data;
    }

    if (!parse_hex_byte(line + 9 + (byte_count * 2), &checksum)) {
        console_puts("ERR: bad checksum byte\n");
        return -1;
    }

    sum += checksum;
    if (sum != 0) {
        console_puts("ERR: checksum mismatch\n");
        return -1;
    }

    if (record_type == 0x00) {
        for (i = 0; i < byte_count; i++) {
            unsigned char data;

            parse_hex_byte(line + 9 + (i * 2), &data);
            *((unsigned char*)(address + i)) = data;
        }

        if (!has_loaded_entry || address < loaded_entry_address) {
            loaded_entry_address = address;
            has_loaded_entry = 1;
        }
        *bytes_loaded += byte_count;
        return 0;
    }

    if (record_type == 0x01) {
        return 1;
    }

    console_puts("ERR: unsupported record type ");
    console_put_hex8(record_type);
    console_putc('\n');
    return -1;
}
#endif

#if !defined(SYSTEM_IMAGE)
static unsigned char boot_find_file(const char** filename) {
    if (fat_find_file("SYS.BIN", &media_file_entry) == FAT_OK) {
        *filename = "SYS.BIN";
        return 1;
    }

    if (fat_find_file("SYSTEM.BIN", &media_file_entry) == FAT_OK) {
        *filename = "SYSTEM.BIN";
        return 1;
    }

    return 0;
}

unsigned char commands_boot_system(void) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int max_bytes;
    const char* filename = 0;

    console_puts("Boot ");
    console_puts(block_backend_name(MEDIA_DEFAULT_BACKEND));
    console_puts(": init\n");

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

    if (!boot_find_file(&filename)) {
        console_puts("Boot file not found\n");
        return 0;
    }

    console_puts("Loading ");
    console_puts(filename);
    console_puts(" to $");
    console_put_hex16(MEDIA_DEFAULT_LOAD_ADDR);
    console_putc('\n');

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
    console_puts("Loaded ");
    console_put_hex16(bytes_read);
    console_puts(" bytes\n");
    console_puts("Running ");
    console_put_hex16(MEDIA_DEFAULT_LOAD_ADDR);
    console_putc('\n');

    bios_run_program(MEDIA_DEFAULT_LOAD_ADDR);
    return 1;
}
#else
unsigned char commands_boot_system(void) {
    return 0;
}
#endif

#if defined(SYSTEM_IMAGE) || defined(FULL_COMMANDS)
static void command_help(int argc, char* argv[]) {
    unsigned int i;

    (void)argc;
    (void)argv;

    for (i = 0; i < COMMAND_COUNT; i++) {
        console_puts(command_table[i].help);
        console_putc('\n');
    }

#if defined(SYSTEM_CORE_ONLY)
    console_puts("apps: led, lcd, vera, debug, media, sd\n");
    console_puts("debug <dump|fill|write|reg|loadhex|help> ...\n");
#endif
}
#endif

#if defined(FULL_COMMANDS)
static void command_ver(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    console_puts("\r\nJRE8BOS (" SYSTEM_NAME ") v0.2\r\n");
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
#endif

#if defined(FULL_COMMANDS)
static void command_dump(int argc, char* argv[]) {
    unsigned int address;
    unsigned int length = 0x40;

    if (argc < 2 || argc > 3) {
        console_puts("Usage: dump <addr> [len]\n");
        return;
    }

    if (!parse_address_arg(argv[1], &address)) {
        console_puts("ERR: bad address\n");
        return;
    }

    if (argc == 3 && !parse_address_arg(argv[2], &length)) {
        console_puts("ERR: bad length\n");
        return;
    }

    dump_memory_bytes((const unsigned char*)address, address, length);
}
#endif

#if defined(FULL_COMMANDS)
static void command_fill(int argc, char* argv[]) {
    unsigned int address;
    unsigned int length;
    unsigned int i;
    unsigned char value;
    unsigned char* dest;

    if (argc != 4) {
        console_puts("Usage: fill <addr> <len> <byte>\n");
        return;
    }

    if (!parse_address_arg(argv[1], &address)) {
        console_puts("ERR: bad address\n");
        return;
    }
    if (!parse_address_arg(argv[2], &length)) {
        console_puts("ERR: bad length\n");
        return;
    }
    if (!parse_hex_byte_arg(argv[3], &value)) {
        console_puts("ERR: bad byte\n");
        return;
    }

    dest = (unsigned char*)address;
    for (i = 0; i < length; i++) {
        dest[i] = value;
    }

    console_puts("Filled ");
    console_put_hex16(length);
    console_puts(" bytes at ");
    console_put_hex16(address);
    console_putc('\n');
}
#endif

#if defined(FULL_COMMANDS)
static void command_lcd(int argc, char* argv[]) {
    int i;
    unsigned char x;
    unsigned char y;
    char* comma;

    if (argc < 2) {
        console_puts("Usage: lcd <clear|echo|goto> ...\n");
        console_puts("  lcd clear\n");
        console_puts("  lcd echo <text...>\n");
        console_puts("  lcd goto x,y\n");
        return;
    }

    if (strcmp(argv[1], "clear") == 0) {
        if (argc != 2) {
            console_puts("Usage: lcd clear\n");
            return;
        }
        bios_lcd_clear();
        return;
    }

    if (strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            console_puts("Usage: lcd echo <text...>\n");
            return;
        }

        for (i = 2; i < argc; i++) {
            if (i > 2) {
                bios_lcd_putc(' ');
            }
            bios_lcd_puts(argv[i]);
        }
        return;
    }

    if (strcmp(argv[1], "goto") == 0) {
        if (argc != 3) {
            console_puts("Usage: lcd goto x,y\n");
            return;
        }

        comma = strchr(argv[2], ',');
        if (comma == 0) {
            console_puts("ERR: expected x,y\n");
            return;
        }

        *comma = '\0';
        if (!parse_dec_u8_arg(argv[2], &x) || !parse_dec_u8_arg(comma + 1, &y)) {
            console_puts("ERR: x and y must be 0..255\n");
            return;
        }

        bios_lcd_goto(x, y);
        return;
    }

    console_puts("ERR: unknown lcd command\n");
}
#endif

#if defined(FULL_COMMANDS)
static void command_vera(int argc, char* argv[]) {
    int i;
    const char* p;
    unsigned char x;
    unsigned char y;
    char* comma;

    if (argc < 2) {
        console_puts("Usage: vera <clear|echo|goto> ...\n");
        console_puts("  vera clear\n");
        console_puts("  vera echo <text...>  (supports \\n, \\r, \\t, \\\\)\n");
        console_puts("  vera goto x,y\n");
        return;
    }

    if (strcmp(argv[1], "clear") == 0) {
        if (argc != 2) {
            console_puts("Usage: vera clear\n");
            return;
        }
        bios_vera_clear();
        return;
    }

    if (strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            console_puts("Usage: vera echo <text...>  (supports \\n, \\r, \\t, \\\\)\n");
            return;
        }

        for (i = 2; i < argc; i++) {
            if (i > 2) {
                bios_vera_putc(' ');
            }

            p = argv[i];
            while (*p != '\0') {
                if (*p == '\\') {
                    p++;
                    if (*p == '\0') {
                        bios_vera_putc('\\');
                        break;
                    }

                    if (*p == 'n') {
                        bios_vera_putc('\n');
                    } else if (*p == 'r') {
                        bios_vera_putc('\r');
                    } else if (*p == 't') {
                        bios_vera_putc('\t');
                    } else {
                        bios_vera_putc('\\');
                        bios_vera_putc(*p);
                    }
                } else {
                    bios_vera_putc(*p);
                }

                p++;
            }
        }
        bios_vera_putc('\n');
        return;
    }

    if (strcmp(argv[1], "goto") == 0) {
        if (argc != 3) {
            console_puts("Usage: vera goto x,y\n");
            return;
        }

        comma = strchr(argv[2], ',');
        if (comma == 0) {
            console_puts("ERR: expected x,y\n");
            return;
        }

        *comma = '\0';
        if (!parse_dec_u8_arg(argv[2], &x) || !parse_dec_u8_arg(comma + 1, &y)) {
            console_puts("ERR: x and y must be 0..255\n");
            return;
        }

        bios_vera_goto(x, y);
        return;
    }

    console_puts("ERR: unknown vera command\n");
}
#endif

#if defined(FULL_COMMANDS)
static int parse_led_arg(const char* s, unsigned char* led) {
    if (s[0] < '1' || s[0] > '9' || s[1] != '\0') {
        return 0;
    }

    *led = (unsigned char)(s[0] - '0');
    return 1;
}
#endif

#if defined(FULL_COMMANDS)
static void command_led(int argc, char* argv[]) {
    unsigned char count;
    unsigned char led;
    unsigned char on;

    if (argc != 3) {
        console_puts("Usage: led <all|n> <on|off>\n");
        return;
    }

    if (strcmp(argv[2], "on") == 0) {
        on = 1;
    } else if (strcmp(argv[2], "off") == 0) {
        on = 0;
    } else {
        console_puts("ERR: expected on or off\n");
        return;
    }

    count = bios_led_count();

    if (strcmp(argv[1], "all") == 0) {
        for (led = 1; led <= count; led++) {
            bios_led_set(led, on);
        }
        return;
    }

    if (!parse_led_arg(argv[1], &led) || led > count) {
        console_puts("ERR: bad LED number\n");
        return;
    }

    bios_led_set(led, on);
}
#endif

#if defined(FULL_COMMANDS)
static void command_loadhex(int argc, char* argv[]) {
    char line[HEX_LINE_BUFFER];
    unsigned int bytes_loaded = 0;
    int status;

    (void)argc;
    (void)argv;

    console_puts("Paste Intel HEX, end with EOF record (:00000001FF)\n");
    has_loaded_entry = 0;
    loaded_byte_count = 0;

    while (1) {
        console_getline(line, HEX_LINE_BUFFER);
        status = load_intel_hex_line(line, &bytes_loaded);

        if (status < 0) {
            console_puts("Load failed\n");
            return;
        }

        if (status > 0) {
            break;
        }
    }

    console_puts("Loaded ");
    console_put_hex16(bytes_loaded);
    console_puts(" bytes");

    if (has_loaded_entry) {
        console_puts(" at ");
        console_put_hex16(loaded_entry_address);
    }

    loaded_byte_count = bytes_loaded;
    console_putc('\n');
}
#endif

#if defined(FULL_COMMANDS)
static void command_reg(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    bios_dump_registers();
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

    console_puts("Running ");
    console_put_hex16(address);
    console_putc('\n');
    bios_run_program(address);
}

#if defined(FULL_COMMANDS)
static void command_write(int argc, char* argv[]) {
    unsigned int address;
    unsigned int i;
    unsigned char value;
    unsigned char* dest;

    if (argc < 3) {
        console_puts("Usage: write <addr> <byte...>\n");
        return;
    }

    if (!parse_address_arg(argv[1], &address)) {
        console_puts("ERR: bad address\n");
        return;
    }

    dest = (unsigned char*)address;
    for (i = 2; i < (unsigned int)argc; i++) {
        if (!parse_hex_byte_arg(argv[i], &value)) {
            console_puts("ERR: bad byte\n");
            return;
        }
        dest[i - 2] = value;
    }

    console_puts("Wrote ");
    console_put_hex16((unsigned int)(argc - 2));
    console_puts(" bytes at ");
    console_put_hex16(address);
    console_putc('\n');
}
#endif

#if defined(FULL_COMMANDS)
static void command_sd(int argc, char* argv[]) {
    unsigned int lba = 0;
    unsigned char i;
    unsigned char arg_index = 1;
    block_device_backend_t backend = media_backend;
    block_device_status_t status;

    if (argc > 3) {
        console_puts("Usage: sd [gpio|vera] [hex_lba]\n");
        return;
    }

    if (argc > arg_index && parse_block_backend_arg(argv[arg_index], &backend)) {
        arg_index++;
    }

    if (argc > arg_index) {
        if (!parse_address_arg(argv[arg_index], &lba)) {
            console_puts("ERR: bad hex LBA\n");
            return;
        }
        arg_index++;
    }

    if (argc != arg_index) {
        console_puts("Usage: sd [gpio|vera] [hex_lba]\n");
        return;
    }

    if (!block_device_set_backend(backend)) {
        console_puts("ERR: SPI device not supported\n");
        return;
    }
    if (backend != media_backend) {
        media_ready = 0;
    }
    media_backend = backend;

    status = block_device_init();
    if (status != BD_OK) {
        console_puts("SD ");
        console_puts(block_backend_name(backend));
        console_puts(" init: ");
        console_puts(block_status_text(status));
        console_putc('\n');
        return;
    }

    status = block_device_read(lba, sd_command_sector_buffer);
    if (status != BD_OK) {
        console_puts("SD ");
        console_puts(block_backend_name(backend));
        console_puts(" read: ");
        console_puts(block_status_text(status));
        console_putc('\n');
        return;
    }

    console_puts("SD[");
    console_puts(block_backend_name(backend));
    console_putc(':');
    console_put_hex16(lba);
    console_puts("]:");
    for (i = 0; i < 16; i++) {
        console_putc(' ');
        console_put_hex8(sd_command_sector_buffer[i]);
    }
    console_puts(" sig=");
    console_put_hex8(sd_command_sector_buffer[510]);
    console_put_hex8(sd_command_sector_buffer[511]);
    console_putc('\n');
}
#endif

static void command_media(int argc, char* argv[]) {
    fat_status_t status;
#if defined(FULL_COMMANDS)
    unsigned int count;
#endif
    unsigned int i;
    block_device_backend_t backend;
#if defined(_FATDIAG)
    fat_diag_t diag;
#endif

    if (argc < 2) {
#if defined(FULL_COMMANDS)
        console_puts("Usage: media <init [gpio|vera]|label|dir|info|load|dump> ...\n");
#else
        console_puts("Usage: media <init [gpio|vera]|load> ...\n");
#endif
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

    if (!media_ready) {
        console_puts("ERR: run media init first\n");
        return;
    }

#if defined(FULL_COMMANDS)
    if (strcmp(argv[1], "label") == 0) {
        status = fat_get_volume_label(sd_command_volume_label, sizeof(sd_command_volume_label));
        if (status == FAT_OK) {
            console_puts("VOL: ");
            if (sd_command_volume_label[0]) {
                console_puts(sd_command_volume_label);
            } else {
                console_puts("<empty>");
            }
            console_putc('\n');
        } else if (status == FAT_ERR_NOTFOUND) {
            console_puts("VOL: <none>\n");
        } else {
            media_ready = 0;
            console_puts("VOL: ");
            console_puts(fat_status_text(status));
            console_putc('\n');
        }
        return;
    }

    if (strcmp(argv[1], "dir") == 0) {
        status = fat_list_files(media_entries, FAT_MAX_FILES, &count);
        if (status != FAT_OK) {
            media_ready = 0;
            console_puts("FAT dir: ");
            console_puts(fat_status_text(status));
            console_putc('\n');
            return;
        }

        console_puts("Files:\n");
        for (i = 0; i < count; i++) {
            if (media_entries[i].is_valid) {
                console_puts("  ");
                console_puts(media_entries[i].filename);
                console_puts(" ");
                console_put_hex16((unsigned int)(media_entries[i].file_size >> 16));
                console_put_hex16((unsigned int)media_entries[i].file_size);
                console_putc('\n');
            }
        }
        return;
    }

    if (strcmp(argv[1], "info") == 0) {
        if (argc != 3) {
            console_puts("Usage: media info <filename>\n");
            return;
        }

        status = fat_find_file(argv[2], &media_file_entry);
        if (status != FAT_OK) {
            media_ready = 0;
            console_puts("File not found\n");
            return;
        }
        console_puts(argv[2]);
        console_puts(" size=");
        console_put_hex16((unsigned int)(media_file_entry.file_size >> 16));
        console_put_hex16((unsigned int)media_file_entry.file_size);
        console_puts(" cluster=");
        console_put_hex16(media_file_entry.start_cluster);
        console_putc('\n');
        return;
    }
#endif

    if (strcmp(argv[1], "load") == 0) {
        unsigned int bytes_read;
        unsigned int max_bytes;
        unsigned int load_address = MEDIA_DEFAULT_LOAD_ADDR;
#if defined(FULL_COMMANDS)
        unsigned char dump_after_load = 0;
        unsigned char saw_address = 0;
        unsigned char saw_dump = 0;
#else
        unsigned char saw_address = 0;
#endif

#if defined(FULL_COMMANDS)
        if (argc < 3 || argc > 5) {
            console_puts("Usage: media load <filename> [addr] [dump]\n");
            return;
        }
#else
        if (argc < 3 || argc > 4) {
            console_puts("Usage: media load <filename> [addr]\n");
            return;
        }
#endif

        for (i = 3; i < (unsigned int)argc; i++) {
#if defined(FULL_COMMANDS)
            if (strcmp(argv[i], "dump") == 0) {
                if (saw_dump) {
                    console_puts("ERR: duplicate dump\n");
                    return;
                }
                saw_dump = 1;
                dump_after_load = 1;
                continue;
            }
#endif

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
            media_ready = 0;
            console_puts("File not found\n");
            return;
        }
        console_puts("Loading ");
        console_puts(argv[2]);
        console_puts(" to $");
        console_put_hex16(load_address);
        console_putc('\n');
        loaded_entry_address = load_address;
        loaded_byte_count = 0;
        has_loaded_entry = 1;
        max_bytes = (media_file_entry.file_size > 0xFFFFUL) ? 0xFFFFU : (unsigned int)media_file_entry.file_size;
        status = fat_read_file_bytes(&media_file_entry, 0, (unsigned char*)load_address, max_bytes, &bytes_read);
        if (status != FAT_OK) {
            media_ready = 0;
            console_puts("Load failed\n");
            return;
        }
        loaded_byte_count = bytes_read;
        console_puts("Loaded ");
        console_put_hex16(bytes_read);
        console_puts(" bytes\n");

#if defined(FULL_COMMANDS)
        if (dump_after_load) {
            dump_memory_bytes((const unsigned char*)loaded_entry_address, loaded_entry_address, loaded_byte_count);
        }
#endif
        return;
    }

#if defined(FULL_COMMANDS)
    if (strcmp(argv[1], "dump") == 0) {
        unsigned int bytes_read;
        unsigned int length = 0x40;

        if (argc != 3 && argc != 4) {
            console_puts("Usage: media dump <filename> [len]\n");
            return;
        }

        if (argc == 4 && !parse_address_arg(argv[3], &length)) {
            console_puts("ERR: bad length\n");
            return;
        }

        status = fat_find_file(argv[2], &media_file_entry);
        if (status != FAT_OK) {
            media_ready = 0;
            console_puts("File not found\n");
            return;
        }

        if (length > sizeof(sd_command_sector_buffer)) {
            length = sizeof(sd_command_sector_buffer);
        }
        if ((unsigned long)length > media_file_entry.file_size) {
            length = (unsigned int)media_file_entry.file_size;
        }

        status = fat_read_file_bytes(&media_file_entry, 0, sd_command_sector_buffer, length, &bytes_read);
        if (status != FAT_OK) {
            media_ready = 0;
            console_puts("Dump failed\n");
            return;
        }
        if (bytes_read < length) {
            length = bytes_read;
        }

        console_puts(argv[2]);
        console_puts(":\n");
        dump_memory_bytes(sd_command_sector_buffer, 0, length);
        return;
    }
#endif

#if defined(SYSTEM_CORE_ONLY)
    if (try_transient_command(current_command_line, "media")) {
        return;
    }
#endif
    console_puts("ERR: unknown media command\n");
}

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
