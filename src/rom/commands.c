#include "commands.h"
#include "console.h"
#include "boot_services.h"
#include "block_device.h"
#include "boot_handoff.h"
#include "fat_read.h"
#include "sys_util.h"

#define INPUT_BUFFER 64
#define MAX_COMMAND_ARGS 8
#define MEDIA_PREPARE_ATTEMPTS 3

#if defined(_Z80)
#ifndef BOOT_SYSTEM_LOAD_ADDR
#define BOOT_SYSTEM_LOAD_ADDR 0x8800
#endif
#define MEDIA_DEFAULT_LOAD_ADDR BOOT_SYSTEM_LOAD_ADDR
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_VERA_SD
#elif defined(_6502)
#ifndef BOOT_SYSTEM_LOAD_ADDR
#define BOOT_SYSTEM_LOAD_ADDR 0x0910
#endif
#define MEDIA_DEFAULT_LOAD_ADDR BOOT_SYSTEM_LOAD_ADDR
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_VERA_SD
#else
#define MEDIA_DEFAULT_LOAD_ADDR 0x8000
#define MEDIA_DEFAULT_BACKEND BLOCK_DEVICE_BACKEND_VERA_SD
#endif

#if defined(_6502)
#ifndef BOOT_RESIDENT_LOAD_ADDR
#define BOOT_RESIDENT_LOAD_ADDR 0x8100
#endif
#ifndef BOOT_STAGE_LOAD_ADDR
#define BOOT_STAGE_LOAD_ADDR MEDIA_DEFAULT_LOAD_ADDR
#endif
#else
#ifndef BOOT_RESIDENT_LOAD_ADDR
#define BOOT_RESIDENT_LOAD_ADDR MEDIA_DEFAULT_LOAD_ADDR
#endif
#endif

#if defined(JRE_TRACE)
#define trace_puts console_puts
#define trace_putc console_putc
#define trace_put_hex16 console_put_hex16
#define trace_put_dec16 console_put_dec16
#else
#define trace_puts(s) ((void)0)
#define trace_putc(c) ((void)0)
#define trace_put_hex16(v) ((void)0)
#define trace_put_dec16(v) ((void)0)
#endif

typedef void (*command_handler_t)(int argc, char* argv[]);

typedef struct {
    const char* name;
    command_handler_t handler;
    const char* help;
} command_entry_t;

static void command_help(int argc, char* argv[]);
static void command_boot(int argc, char* argv[]);
static void command_media(int argc, char* argv[]);
static void command_run(int argc, char* argv[]);
static void command_vtest(int argc, char* argv[]);

static const command_entry_t command_table[] = {
    { "help", command_help, "help - list ROM commands" },
#if defined(_6502)
    { "boot", command_boot, "boot - load and run STAGE0.BIN" },
#elif defined(_Z80)
    { "boot", command_boot, "boot - load and run SYS.BIN" },
#else
    { "boot", command_boot, "boot - load and run system image" },
#endif
    { "media", command_media, "media <init|sector> ..." },
    { "run", command_run, "run [addr]" },
    { "vtest", command_vtest, "vtest - VERA register readback" },
};

#define COMMAND_COUNT (sizeof(command_table) / sizeof(command_table[0]))

static unsigned int loaded_entry_address;
static unsigned int loaded_byte_count;
static unsigned char has_loaded_entry;
static unsigned char media_ready;
static block_device_backend_t media_backend = MEDIA_DEFAULT_BACKEND;
static unsigned char media_sector_buffer[BLOCK_SIZE];
static fat_dirent_t media_file_entry;
static fat_dirent_t media_system_entry;

static int rom_strcmp(const char* a, const char* b) {
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) {
            return (int)((unsigned char)*a - (unsigned char)*b);
        }
        a++;
        b++;
    }

    return (int)((unsigned char)*a - (unsigned char)*b);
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

static const char* block_backend_name(block_device_backend_t backend) {
    (void)backend;
    return "vera";
}

static unsigned char parse_block_backend_arg(const char* s, block_device_backend_t* backend) {
    if (rom_strcmp(s, "vera") == 0) {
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

static fat_status_t boot_find_file(const char** filename) {
    fat_status_t status;

#if defined(_6502)
    status = fat_find_file("STAGE0.BIN", &media_file_entry);
    if (status == FAT_OK) {
        *filename = "STAGE0.BIN";
    }
#elif defined(_Z80)
    status = fat_find_file("SYS.BIN", &media_file_entry);
    if (status == FAT_OK) {
        *filename = "SYS.BIN";
    }
#else
    status = FAT_ERR_NOTFOUND;
#endif
    return status;
}

#if defined(_6502)
static fat_status_t boot_prepare_handoff(void) {
    fat_status_t status;
    unsigned int sector_count;
    unsigned int* sector_list = (unsigned int*)BOOT_HANDOFF_SECTOR_LIST_ADDR;
    boot_handoff_t* handoff = BOOT_HANDOFF_PARAMS;

    status = fat_find_file("SYSTEM.BIN", &media_system_entry);
    if (status != FAT_OK) {
        return status;
    }

    if (media_system_entry.file_size > 0xFFFFUL) {
        return FAT_ERR_DENIED;
    }

    status = fat_build_sector_list(&media_system_entry, sector_list, BOOT_HANDOFF_MAX_SECTORS, &sector_count);
    if (status != FAT_OK) {
        return status;
    }

    handoff->magic = BOOT_HANDOFF_MAGIC;
    handoff->image_size = (unsigned int)media_system_entry.file_size;
    handoff->sector_count = sector_count;
    handoff->sector_list_addr = BOOT_HANDOFF_SECTOR_LIST_ADDR;
    handoff->load_addr = BOOT_RESIDENT_LOAD_ADDR;
    handoff->entry_addr = BOOT_RESIDENT_LOAD_ADDR;
    handoff->high_capacity = block_device_is_high_capacity();
    return FAT_OK;
}
#endif

unsigned char commands_boot_system(void) {
    fat_status_t status;
    unsigned int bytes_read;
    unsigned int max_bytes;
    const char* filename = 0;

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

#if defined(_6502)
    status = boot_prepare_handoff();
    if (status != FAT_OK) {
        console_puts("Boot system: ");
        console_puts(fat_status_text(status));
        console_putc('\n');
        return 0;
    }
#endif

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
    trace_puts("...\n");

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
    trace_put_dec16(bytes_read);
#if defined(_6502)
    trace_puts(" bytes, running $");
    trace_put_hex16(BOOT_STAGE_LOAD_ADDR);
    trace_puts(" -> $");
    trace_put_hex16(BOOT_RESIDENT_LOAD_ADDR);
    trace_putc('\n');
#else
    trace_puts(" bytes, running ");
    trace_putc('$');
    trace_put_hex16(MEDIA_DEFAULT_LOAD_ADDR);
    trace_putc('\n');
#endif

    boot_run_program(MEDIA_DEFAULT_LOAD_ADDR);
    return 1;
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

static void command_boot(int argc, char* argv[]) {
    (void)argv;

    if (argc != 1) {
        console_puts("Usage: boot\n");
        return;
    }

    (void)commands_boot_system();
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
        console_puts("S:i $");
        console_put_hex8((unsigned char)bd_status);
        console_putc('\n');
        return;
    }

    bd_status = block_device_read(lba, media_sector_buffer);
    if (bd_status != BD_OK) {
        console_puts("S:r $");
        console_put_hex8((unsigned char)bd_status);
        console_putc('\n');
        return;
    }

    console_putc('S');
    console_putc('$');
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

static void command_media(int argc, char* argv[]) {
    fat_status_t status;
    block_device_backend_t backend;

    if (argc < 2) {
        console_puts("Usage: media <init|sector> ...\n");
        return;
    }

    if (rom_strcmp(argv[1], "init") == 0) {
        backend = media_backend;
        if (argc > 3) {
            console_puts("Usage: media init [vera]\n");
            return;
        }
        if (argc == 3 && !parse_block_backend_arg(argv[2], &backend)) {
            console_puts("ERR: expected vera\n");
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
        return;
    }

    if (rom_strcmp(argv[1], "sector") == 0) {
        unsigned char arg_index = 2;
        unsigned int lba = 0;

        backend = media_backend;
        if (argc > arg_index && parse_block_backend_arg(argv[arg_index], &backend)) {
            arg_index++;
        }
        if (argc > arg_index) {
            if (!sys_parse_address_arg(argv[arg_index], &lba)) {
                console_puts("ERR: bad LBA ");
                console_puts(argv[arg_index]);
                console_putc('\n');
                return;
            }
            arg_index++;
        }
        if (argc != arg_index) {
            console_puts("Usage: media sector [vera] [lba]\n");
            return;
        }

        media_print_sector_sample(backend, lba);
        return;
    }

    console_puts("ERR: unknown media command\n");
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
    trace_putc('$');
    trace_put_hex16(address);
    trace_putc('\n');
    boot_run_program(address);
}

static void vtest_register(unsigned char reg, unsigned char value, unsigned char* ok) {
    unsigned char old_value;
    unsigned char read_value;

    old_value = boot_vera_read_reg(reg);
    boot_vera_write_reg(reg, value);
    read_value = boot_vera_read_reg(reg);
    boot_vera_write_reg(reg, old_value);

    console_puts("r$");
    console_put_hex8(reg);
    console_puts(" w$");
    console_put_hex8(value);
    console_puts(" r$");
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

void commands_execute(const char* cmd) {
    char buffer[INPUT_BUFFER];
    char* argv[MAX_COMMAND_ARGS];
    int argc;
    unsigned int i;

    if (cmd[0] == '\0') {
        return;
    }

    for (i = 0; i < INPUT_BUFFER - 1 && cmd[i] != '\0'; i++) {
        buffer[i] = cmd[i];
    }
    buffer[i] = '\0';

    argc = tokenize_command(buffer, argv, MAX_COMMAND_ARGS);
    if (argc == 0) {
        return;
    }

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (rom_strcmp(argv[0], command_table[i].name) == 0) {
            command_table[i].handler(argc, argv);
            return;
        }
    }

    console_puts("Unknown command: ");
    console_puts(argv[0]);
    console_putc('\n');
}
