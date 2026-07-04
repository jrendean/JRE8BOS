#include "commands.h"
#include "console.h"
#include "platform.h"
#include "sd_spi.h"
#include "block_device.h"
#include "fat_read.h"
#include "driver_vera_sd.h"
#include <string.h>

#define INPUT_BUFFER 96
#define MAX_COMMAND_ARGS 8
#define HEX_LINE_BUFFER 64
#define PROBE_RAM_BSS_ADDR   0x8000U
#define PROBE_RAM_DATA_ADDR  0x8001U
#define PROBE_RAM_MAGIC_ADDR 0x8002U
#define PROBE_RAM_MAGIC      0x5AU

typedef void (*command_handler_t)(int argc, char* argv[]);

typedef struct {
    const char* name;
    command_handler_t handler;
    const char* help;
} command_entry_t;

static void command_echo(int argc, char* argv[]);
static void command_help(int argc, char* argv[]);
static void command_ver(int argc, char* argv[]);
static void command_dump(int argc, char* argv[]);
static void command_lcd(int argc, char* argv[]);
static void command_probe(int argc, char* argv[]);
static void command_vera(int argc, char* argv[]);
static void command_led(int argc, char* argv[]);
static void command_loadhex(int argc, char* argv[]);
static void command_run(int argc, char* argv[]);
static void command_sd(int argc, char* argv[]);
static void command_sd2(int argc, char* argv[]);
static void command_media(int argc, char* argv[]);

static const command_entry_t command_table[] = {
    { "dump", command_dump, "dump - display CPU registers" },
    { "echo", command_echo, "echo [args...] - print arguments" },
    { "help", command_help, "help - list commands" },
    { "lcd", command_lcd, "lcd <clear|echo|goto> ... - control LCD" },
    { "led", command_led, "led <all|n> <on|off> - set LEDs" },
    { "loadhex", command_loadhex, "loadhex - load Intel HEX over serial" },
#if defined(_Z80)
    { "media", command_media, "media <init|label|dir|info|load> - media/FAT operations" },
#else
    { "media", command_media, "media <init|dir|info|load> - media/FAT operations" },
#endif
    { "probe", command_probe, "probe <bss|data> <get|set value> - test mutable storage" },
    { "run", command_run, "run [addr] - execute loaded code" },
    { "sd", command_sd, "sd <status|bus|probe|init|read lba|label|raw> - SD card diagnostics" },
    { "sd2", command_sd2, "sd2 [hex_lba] - one-shot VERA SPI SD init + read" },
    { "vera", command_vera, "vera <clear|echo|goto> ... - control VERA" },
    { "ver", command_ver, "ver - display system version" },
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static unsigned int loaded_entry_address = 0;
static unsigned char has_loaded_entry = 0;
#if defined(_Z80)
#define MEDIA_ENTRIES_ADDR              0x8800U
#define MEDIA_FILE_ENTRY_ADDR           0x8D00U
#define SD_COMMAND_VOLUME_LABEL_ADDR    0x8D20U
#define SD_COMMAND_SECTOR_BUFFER_ADDR   0x8E00U

#define media_entries ((fat_dirent_t*)(unsigned int)MEDIA_ENTRIES_ADDR)
#define media_file_entry (*((fat_dirent_t*)(unsigned int)MEDIA_FILE_ENTRY_ADDR))
#define sd_command_volume_label ((char*)(unsigned int)SD_COMMAND_VOLUME_LABEL_ADDR)
#define sd_command_sector_buffer ((unsigned char*)(unsigned int)SD_COMMAND_SECTOR_BUFFER_ADDR)
#else
static fat_dirent_t media_entries[FAT_MAX_FILES];
static fat_dirent_t media_file_entry;
static char sd_command_volume_label[12];
static unsigned char sd_command_sector_buffer[512];
#endif
static unsigned int sd_command_lba;
static sd_spi_status_t sd_command_sd_status;
static fat_status_t sd_command_fat_status;
static unsigned char sd_command_bus;
static unsigned char sd_probe_saved_bus;
#if defined(_Z80)
static sd_spi_status_t sd2_last_status;
#define MEDIA_Z80_READY_ADDR 0x8712U
static unsigned char* media_z80_ready_ptr(void) {
    return (unsigned char*)(unsigned int)MEDIA_Z80_READY_ADDR;
}
#define media_z80_ready (*media_z80_ready_ptr())
#define SD2_SECTOR_BUFFER_ADDR 0x8100U
#define SD2_SECTOR_BUFFER ((unsigned char*)(unsigned int)SD2_SECTOR_BUFFER_ADDR)

static void sd2_driver_write_reg(void* context, unsigned char reg, unsigned char value) {
    (void)context;
    platform_vera_write_reg(reg, value);
}

static unsigned char sd2_driver_read_reg(void* context, unsigned char reg) {
    (void)context;
    return platform_vera_read_reg(reg);
}
#endif

static volatile unsigned char* probe_bss_slot(void) {
    return (volatile unsigned char*)(unsigned int)PROBE_RAM_BSS_ADDR;
}

static volatile unsigned char* probe_data_slot(void) {
    return (volatile unsigned char*)(unsigned int)PROBE_RAM_DATA_ADDR;
}

static volatile unsigned char* probe_magic_slot(void) {
    return (volatile unsigned char*)(unsigned int)PROBE_RAM_MAGIC_ADDR;
}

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

static const char* sd_bus_text(unsigned char bus) {
    if (bus == PLATFORM_SPI_BUS_GPIO) {
        return "gpio";
    }
    if (bus == PLATFORM_SPI_BUS_VERA) {
        return "vera";
    }
    return "unknown";
}

static const char* sd_status_text(sd_spi_status_t status) {
    switch (status) {
        case SD_SPI_OK:
            return "ok";
        case SD_SPI_ERR_NO_CARD:
            return "no-card";
        case SD_SPI_ERR_TIMEOUT:
            return "timeout";
        case SD_SPI_ERR_R1:
            return "r1";
        case SD_SPI_ERR_TOKEN:
            return "token";
    }

    return "unknown";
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

#if defined(_Z80)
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

static fat_status_t media_prepare_fat(void) {
    vera_sd_driver_t driver;
    sd_spi_status_t sd_status;
    block_device_status_t bd_status;

#if defined(_Z80)
    /* Match the proven sd2 flow: direct VERA init + LBA0 read before FAT parse. */
    vera_sd_driver_init(&driver, 0, sd2_driver_write_reg, sd2_driver_read_reg);
    sd_status = vera_sd_init_card(&driver);
    if (sd_status != SD_SPI_OK) {
        return fat_status_from_block_status(BD_ERR_IO);
    }
    sd_status = vera_sd_read_block(&driver, 0, SD2_SECTOR_BUFFER);
    if (sd_status != SD_SPI_OK) {
        return fat_status_from_block_status(BD_ERR_IO);
    }

    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_VERA_SD)) {
        return FAT_ERR_MEDIA;
    }
#else
    if (!block_device_set_backend(BLOCK_DEVICE_BACKEND_SD_SPI)) {
        return FAT_ERR_MEDIA;
    }
#endif

    bd_status = block_device_init();
    if (bd_status != BD_OK) {
        return fat_status_from_block_status(bd_status);
    }

    return fat_init();
}
#endif

static void command_sd_status(void) {
    sd_command_sd_status = sd_spi_init();

    console_puts("SD init=");
    console_puts(sd_command_sd_status == SD_SPI_OK ? "yes" : "no");
    console_puts(" bus=");
    console_puts(sd_bus_text(platform_spi_get_bus()));
    console_puts(" last=");
    console_puts(sd_status_text(sd_command_sd_status));
    console_puts(" cmd=");
    console_put_hex8(sd_spi_last_cmd());
    console_puts(" r1=");
    console_put_hex8(sd_spi_last_r1());
    console_puts(" tok=");
    console_put_hex8(sd_spi_last_token());
    console_putc('\n');
}

static void command_sd_read(unsigned int lba) {
    unsigned char i;

    sd_command_sd_status = sd_spi_init();
    if (sd_command_sd_status != SD_SPI_OK) {
        console_puts("SD init: ");
        console_puts(sd_status_text(sd_command_sd_status));
        console_putc('\n');
        return;
    }

    sd_command_sd_status = sd_spi_read_block(lba, sd_command_sector_buffer);
    if (sd_command_sd_status != SD_SPI_OK) {
        console_puts("SD read: ");
        console_puts(sd_status_text(sd_command_sd_status));
        console_putc('\n');
        return;
    }

    console_puts("SD[");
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

static void command_sd_raw(void) {
    unsigned char i;

    platform_spi_set_cs(1);
    (void)platform_spi_transfer(0xFF);
    console_puts(" cs1=");
    for (i = 0; i < 4; i++) {
        if (i != 0) {
            console_putc(',');
        }
        console_put_hex8(platform_spi_transfer(0xFF));
    }

    platform_spi_set_cs(0);
    (void)platform_spi_transfer(0xFF);
    console_puts(" cs0=");
    for (i = 0; i < 4; i++) {
        if (i != 0) {
            console_putc(',');
        }
        console_put_hex8(platform_spi_transfer(0xFF));
    }
    platform_spi_set_cs(1);
    (void)platform_spi_transfer(0xFF);
    console_putc('\n');
}

static void command_sd_probe_bus(unsigned char bus) {
    if (!platform_spi_select_bus(bus)) {
        console_puts("  ");
        console_puts(sd_bus_text(bus));
        console_puts(": unsupported\n");
        return;
    }

    sd_spi_reset();
    sd_command_sd_status = sd_spi_init();

    console_puts("  ");
    console_puts(sd_bus_text(bus));
    console_puts(": ");
    console_puts(sd_status_text(sd_command_sd_status));
    console_puts(" cmd=");
    console_put_hex8(sd_spi_last_cmd());
    console_puts(" r1=");
    console_put_hex8(sd_spi_last_r1());
    console_puts(" tok=");
    console_put_hex8(sd_spi_last_token());
    console_putc('\n');
}

static void command_sd_probe(void) {
    sd_probe_saved_bus = platform_spi_get_bus();

    console_puts("SD probe:\n");
    command_sd_probe_bus(PLATFORM_SPI_BUS_VERA);
    command_sd_probe_bus(PLATFORM_SPI_BUS_GPIO);

    (void)platform_spi_select_bus(sd_probe_saved_bus);
    sd_spi_reset();

    console_puts("SD probe restore bus=");
    console_puts(sd_bus_text(platform_spi_get_bus()));
    console_putc('\n');
}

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

static int parse_u8_arg(const char* s, unsigned char* value) {
    if (parse_dec_u8_arg(s, value)) {
        return 1;
    }

    return parse_hex_byte(s, value);
}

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

static void command_echo(int argc, char* argv[]) {
    int i;

    for (i = 1; i < argc; i++) {
        if (i > 1) {
            console_putc(' ');
        }
        console_puts(argv[i]);
    }

    console_putc('\n');
}

static void command_help(int argc, char* argv[]) {
    unsigned int i;

    (void)argc;
    (void)argv;

    for (i = 0; i < COMMAND_COUNT; i++) {
        console_puts(command_table[i].help);
        console_putc('\n');
    }
}

static void command_ver(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    console_puts("\r\nJRE8BOS v0.2\r\n");
}

static void command_dump(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    dump_registers();
}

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
        lcd_clear();
        return;
    }

    if (strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            console_puts("Usage: lcd echo <text...>\n");
            return;
        }

        for (i = 2; i < argc; i++) {
            if (i > 2) {
                lcd_putc(' ');
            }
            lcd_printstring(argv[i]);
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

        lcd_goto(x, y);
        return;
    }

    console_puts("ERR: unknown lcd command\n");
}

static void command_probe_report(const char* label, volatile unsigned char* value) {
    console_puts(label);
    console_puts(" addr=");
    console_put_hex16((unsigned int)(unsigned long)value);
    console_puts(" value=");
    console_put_hex8(*value);
    console_putc('\n');
}

static void command_probe(int argc, char* argv[]) {
    volatile unsigned char* slot;
    unsigned char value;

    if (*probe_magic_slot() != PROBE_RAM_MAGIC) {
        *probe_bss_slot() = 0x00;
        *probe_data_slot() = 0xA5;
        *probe_magic_slot() = PROBE_RAM_MAGIC;
    }

    if (argc < 2) {
        console_puts("Usage: probe <bss|data|both> <get|set value>\n");
        console_puts("  probe both\n");
        console_puts("  probe bss get\n");
        console_puts("  probe bss set <value>\n");
        console_puts("  probe data get\n");
        console_puts("  probe data set <value>\n");
        return;
    }

    if (strcmp(argv[1], "both") == 0) {
        command_probe_report("bss", probe_bss_slot());
        command_probe_report("data", probe_data_slot());
        return;
    }

    if (argc < 3) {
        console_puts("Usage: probe <bss|data> <get|set value>\n");
        console_puts("  probe bss get\n");
        console_puts("  probe bss set <value>\n");
        console_puts("  probe data get\n");
        console_puts("  probe data set <value>\n");
        return;
    }

    if (strcmp(argv[1], "bss") == 0) {
        slot = probe_bss_slot();
    } else if (strcmp(argv[1], "data") == 0) {
        slot = probe_data_slot();
    } else {
        console_puts("ERR: expected bss, data, or both\n");
        return;
    }

    if (strcmp(argv[2], "get") == 0) {
        command_probe_report(argv[1], slot);
        return;
    }

    if (strcmp(argv[2], "set") == 0) {
        if (argc != 4) {
            console_puts("Usage: probe <bss|data> set <value>\n");
            return;
        }

        if (!parse_u8_arg(argv[3], &value)) {
            console_puts("ERR: value must be decimal or 2-digit hex\n");
            return;
        }

        *slot = value;
        command_probe_report(argv[1], slot);
        return;
    }

    console_puts("ERR: expected get or set\n");
}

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
        vera_clear();
        return;
    }

    if (strcmp(argv[1], "echo") == 0) {
        if (argc < 3) {
            console_puts("Usage: vera echo <text...>  (supports \\n, \\r, \\t, \\\\)\n");
            return;
        }

        for (i = 2; i < argc; i++) {
            if (i > 2) {
                vera_putc(' ');
            }

            p = argv[i];
            while (*p != '\0') {
                if (*p == '\\') {
                    p++;
                    if (*p == '\0') {
                        vera_putc('\\');
                        break;
                    }

                    if (*p == 'n') {
                        vera_putc('\n');
                    } else if (*p == 'r') {
                        vera_putc('\r');
                    } else if (*p == 't') {
                        vera_putc('\t');
                    } else {
                        vera_putc('\\');
                        vera_putc(*p);
                    }
                } else {
                    vera_putc(*p);
                }

                p++;
            }
        }
        vera_putc('\n');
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

        vera_goto(x, y);
        return;
    }

    console_puts("ERR: unknown vera command\n");
}

static int parse_led_arg(const char* s, unsigned char* led) {
    if (s[0] < '1' || s[0] > '9' || s[1] != '\0') {
        return 0;
    }

    *led = (unsigned char)(s[0] - '0');
    return 1;
}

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

    count = platform_led_count();

    if (strcmp(argv[1], "all") == 0) {
        for (led = 1; led <= count; led++) {
            platform_led_set(led, on);
        }
        return;
    }

    if (!parse_led_arg(argv[1], &led) || led > count) {
        console_puts("ERR: bad LED number\n");
        return;
    }

    platform_led_set(led, on);
}

static void command_loadhex(int argc, char* argv[]) {
    char line[HEX_LINE_BUFFER];
    unsigned int bytes_loaded = 0;
    int status;

    (void)argc;
    (void)argv;

    console_puts("Paste Intel HEX, end with EOF record (:00000001FF)\n");
    has_loaded_entry = 0;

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

    console_putc('\n');
}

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
    system_run_program(address);
}

static void command_sd(int argc, char* argv[]) {
    if (argc < 2) {
        console_puts("Usage: sd <status|bus|probe|init|read lba|label|raw>\n");
        return;
    }

    if (strcmp(argv[1], "status") == 0) {
        if (argc != 2) {
            console_puts("Usage: sd status\n");
            return;
        }
        command_sd_status();
        return;
    }

    if (strcmp(argv[1], "init") == 0) {
        if (argc != 2) {
            console_puts("Usage: sd init\n");
            return;
        }

        sd_command_sd_status = sd_spi_init();
        console_puts("SD init: ");
        console_puts(sd_status_text(sd_command_sd_status));
        console_putc('\n');
        return;
    }

    if (strcmp(argv[1], "bus") == 0) {
        if (argc == 2) {
            console_puts("SD bus: ");
            console_puts(sd_bus_text(platform_spi_get_bus()));
            console_putc('\n');
            return;
        }

        if (argc != 3) {
            console_puts("Usage: sd bus [gpio|vera]\n");
            return;
        }

        if (strcmp(argv[2], "gpio") == 0) {
            sd_command_bus = PLATFORM_SPI_BUS_GPIO;
        } else if (strcmp(argv[2], "vera") == 0) {
            sd_command_bus = PLATFORM_SPI_BUS_VERA;
        } else {
            console_puts("ERR: expected gpio or vera\n");
            return;
        }

        if (!platform_spi_select_bus(sd_command_bus)) {
            console_puts("ERR: SD bus not supported\n");
            return;
        }

        sd_spi_reset();
        console_puts("SD bus set to ");
        console_puts(sd_bus_text(platform_spi_get_bus()));
        console_putc('\n');
        return;
    }

    if (strcmp(argv[1], "probe") == 0) {
        if (argc != 2) {
            console_puts("Usage: sd probe\n");
            return;
        }

        command_sd_probe();
        return;
    }

    if (strcmp(argv[1], "read") == 0) {
        if (argc != 3) {
            console_puts("Usage: sd read <hex_lba>\n");
            return;
        }

        if (!parse_address_arg(argv[2], &sd_command_lba)) {
            console_puts("ERR: bad hex LBA\n");
            return;
        }

        command_sd_read(sd_command_lba);
        return;
    }

    if (strcmp(argv[1], "label") == 0) {
        if (argc != 2) {
            console_puts("Usage: sd label\n");
            return;
        }

        sd_command_sd_status = sd_spi_init();
        if (sd_command_sd_status != SD_SPI_OK) {
            console_puts("SD init: ");
            console_puts(sd_status_text(sd_command_sd_status));
            console_putc('\n');
            return;
        }

        sd_command_fat_status = fat_init();
        if (sd_command_fat_status != FAT_OK) {
            console_puts("FAT init: ");
            console_puts(fat_status_text(sd_command_fat_status));
            console_putc('\n');
            return;
        }

        sd_command_fat_status = fat_get_volume_label(sd_command_volume_label, sizeof(sd_command_volume_label));
        if (sd_command_fat_status == FAT_OK) {
            console_puts("SD label: ");
            if (sd_command_volume_label[0]) {
                console_puts(sd_command_volume_label);
            } else {
                console_puts("<empty>");
            }
            console_putc('\n');
        } else if (sd_command_fat_status == FAT_ERR_NOTFOUND) {
            console_puts("SD label: <none>\n");
        } else {
            console_puts("SD label: ");
            console_puts(fat_status_text(sd_command_fat_status));
            console_putc('\n');
        }
        return;
    }

    if (strcmp(argv[1], "raw") == 0) {
        if (argc != 2) {
            console_puts("Usage: sd raw\n");
            return;
        }

        command_sd_raw();
        return;
    }

    console_puts("ERR: unknown sd command\n");
}

#if defined(_Z80)
static void command_sd2_read(unsigned int lba) {
    unsigned char i;
    vera_sd_driver_t driver;

    vera_sd_driver_init(&driver, 0, sd2_driver_write_reg, sd2_driver_read_reg);

    sd2_last_status = vera_sd_init_card(&driver);

    if (sd2_last_status != SD_SPI_OK) {
        console_puts("SD2 init: ");
        console_puts(sd_status_text(sd2_last_status));
        console_putc('\n');
        return;
    }

    sd2_last_status = vera_sd_read_block(&driver, lba, SD2_SECTOR_BUFFER);

    if (sd2_last_status != SD_SPI_OK) {
        console_puts("SD2 read: ");
        console_puts(sd_status_text(sd2_last_status));
        console_putc('\n');
        return;
    }

    console_puts("SD2[");
    console_put_hex16(lba);
    console_puts("]:");
    for (i = 0; i < 16; i++) {
        console_putc(' ');
        console_put_hex8(SD2_SECTOR_BUFFER[i]);
    }
    console_puts(" sig=");
    console_put_hex8(SD2_SECTOR_BUFFER[510]);
    console_put_hex8(SD2_SECTOR_BUFFER[511]);
    console_putc('\n');
}
#endif

static void command_sd2(int argc, char* argv[]) {
#if !defined(_Z80)
    (void)argc;
    (void)argv;
    console_puts("sd2 is available on the Z80 build only\n");
    return;
#else
    unsigned int lba = 0;

    if (argc > 2) {
        console_puts("Usage: sd2 [hex_lba]\n");
        return;
    }

    if (argc == 2) {
        if (!parse_address_arg(argv[1], &lba)) {
            console_puts("ERR: bad hex LBA\n");
            return;
        }
    }

    command_sd2_read(lba);
#endif
}

static void command_media(int argc, char* argv[]) {
#if !defined(_Z80)
    fat_status_t status;
    unsigned int count;
    unsigned int i;

    if (argc < 2) {
        console_puts("Usage: media <init|dir|info|load> ...\n");
        return;
    }

    if (strcmp(argv[1], "init") == 0) {
        status = fat_init();
        console_puts("FAT init: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return;
    }

    if (strcmp(argv[1], "dir") == 0) {
        status = fat_list_files(media_entries, FAT_MAX_FILES, &count);
        if (status != FAT_OK) {
            console_puts("FAT dir error\n");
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

    if (strcmp(argv[1], "load") == 0) {
        unsigned int bytes_read;
        if (argc != 3) {
            console_puts("Usage: media load <filename>\n");
            return;
        }
        status = fat_find_file(argv[2], &media_file_entry);
        if (status != FAT_OK) {
            console_puts("File not found\n");
            return;
        }
        console_puts("Loading ");
        console_puts(argv[2]);
        console_puts(" to $8000\n");
        loaded_entry_address = 0x8000;
        has_loaded_entry = 1;
        status = fat_read_file(&media_file_entry, 0, (unsigned char*)0x8000, &bytes_read);
        if (status != FAT_OK) {
            console_puts("Load failed\n");
            return;
        }
        console_puts("Loaded ");
        console_put_hex16(bytes_read);
        console_puts(" bytes\n");
        return;
    }

    console_puts("ERR: unknown media command\n");
#else
    fat_status_t status;
    unsigned int count;
    unsigned int i;

    if (argc < 2) {
        console_puts("Usage: media <init|label|dir|info|load> ...\n");
        return;
    }

    if (strcmp(argv[1], "init") == 0) {
        fat_diag_t diag;

        status = media_prepare_fat();
        media_z80_ready = (status == FAT_OK) ? 1 : 0;
        console_puts("FAT init: ");
        console_puts(fat_status_text(status));
        console_putc('\n');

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
        return;
    }

    if (!media_z80_ready) {
        console_puts("ERR: run media init first\n");
        return;
    }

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
            media_z80_ready = 0;
            console_puts("VOL: ");
            console_puts(fat_status_text(status));
            console_putc('\n');
        }
        return;
    }

    if (strcmp(argv[1], "dir") == 0) {
        status = fat_list_files(media_entries, FAT_MAX_FILES, &count);
        if (status != FAT_OK) {
            media_z80_ready = 0;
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
            media_z80_ready = 0;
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

    if (strcmp(argv[1], "load") == 0) {
        unsigned int bytes_read;
        if (argc != 3) {
            console_puts("Usage: media load <filename>\n");
            return;
        }

        status = fat_find_file(argv[2], &media_file_entry);
        if (status != FAT_OK) {
            media_z80_ready = 0;
            console_puts("File not found\n");
            return;
        }
        console_puts("Loading ");
        console_puts(argv[2]);
        console_puts(" to $8000\n");
        loaded_entry_address = 0x8000;
        has_loaded_entry = 1;
        status = fat_read_file(&media_file_entry, 0, (unsigned char*)0x8000, &bytes_read);
        if (status != FAT_OK) {
            media_z80_ready = 0;
            console_puts("Load failed\n");
            return;
        }
        console_puts("Loaded ");
        console_put_hex16(bytes_read);
        console_puts(" bytes\n");
        return;
    }

    console_puts("ERR: unknown media command\n");
#endif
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

    console_puts("Unknown command: ");
    console_puts(argv[0]);
    console_putc('\n');
}
