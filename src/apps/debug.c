#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"

static int load_intel_hex_line(const char* line, unsigned int* bytes_loaded, unsigned int* entry_address, unsigned char* has_entry) {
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
        app_puts("ERR: expected ':'\n");
        return -1;
    }

    /* Validate the fixed header before even forming its later field pointers. */
    if (app_strlen(line) < 11 ||
        !app_parse_hex_byte(line + 1, &byte_count) ||
        !app_parse_hex_word(line + 3, &address) ||
        !app_parse_hex_byte(line + 7, &record_type)) {
        app_puts("ERR: bad record header\n");
        return -1;
    }

    if (app_strlen(line) < (unsigned int)(11 + (byte_count * 2))) {
        app_puts("ERR: short record\n");
        return -1;
    }

    sum = byte_count;
    sum += (unsigned char)(address >> 8);
    sum += (unsigned char)address;
    sum += record_type;

    for (i = 0; i < byte_count; i++) {
        unsigned char data;

        if (!app_parse_hex_byte(line + 9 + (i * 2), &data)) {
            app_puts("ERR: bad data byte\n");
            return -1;
        }

        sum += data;
    }

    if (!app_parse_hex_byte(line + 9 + (byte_count * 2), &checksum)) {
        app_puts("ERR: bad checksum byte\n");
        return -1;
    }

    sum += checksum;
    if (sum != 0) {
        app_puts("ERR: checksum mismatch\n");
        return -1;
    }

    if (record_type == 0x00) {
        for (i = 0; i < byte_count; i++) {
            unsigned char data;

            app_parse_hex_byte(line + 9 + (i * 2), &data);
            *((unsigned char*)(address + i)) = data;
        }

        if (!*has_entry || address < *entry_address) {
            *entry_address = address;
            *has_entry = 1;
        }
        *bytes_loaded += byte_count;
        return 0;
    }

    if (record_type == 0x01) {
        return 1;
    }

    app_puts("ERR: unsupported record type ");
    app_put_hex8(record_type);
    app_putc('\n');
    return -1;
}

static void debug_help(void) {
    app_puts("debug dump <addr> [len]\n");
    app_puts("debug fill <addr> <len> <byte>\n");
    app_puts("debug write <addr> <byte...>\n");
    app_puts("debug reg\n");
    app_puts("debug loadhex\n");
    app_puts("debug run <addr>\n");
}

static void debug_dump(int argc, char* argv[]) {
    unsigned int address;
    unsigned int length = 0x40;

    if (argc < 3 || argc > 4) {
        app_puts("Usage: debug dump <addr> [len]\n");
        return;
    }

    if (!app_parse_address_arg(argv[2], &address)) {
        app_puts("ERR: bad address\n");
        return;
    }

    if (argc == 4 && !app_parse_number_arg(argv[3], &length)) {
        app_puts("ERR: bad length ");
        app_puts(argv[3]);
        app_putc('\n');
        return;
    }

    app_dump_memory_bytes((const unsigned char*)address, address, length);
}

static void debug_fill(int argc, char* argv[]) {
    unsigned int address;
    unsigned int length;
    unsigned int i;
    unsigned char value;
    unsigned char* dest;

    if (argc != 5) {
        app_puts("Usage: debug fill <addr> <len> <byte>\n");
        return;
    }

    if (!app_parse_address_arg(argv[2], &address)) {
        app_puts("ERR: bad address\n");
        return;
    }
    if (!app_parse_number_arg(argv[3], &length)) {
        app_puts("ERR: bad length ");
        app_puts(argv[3]);
        app_putc('\n');
        return;
    }
    if (!app_parse_hex_byte_arg(argv[4], &value)) {
        app_puts("ERR: bad byte\n");
        return;
    }

    dest = (unsigned char*)address;
    for (i = 0; i < length; i++) {
        dest[i] = value;
    }

    app_puts("Filled ");
    app_putc('$');
    app_put_hex16(length);
    app_puts(" bytes at $");
    app_put_hex16(address);
    app_putc('\n');
}

static void debug_write(int argc, char* argv[]) {
    unsigned int address;
    unsigned int i;
    unsigned char value;
    unsigned char* dest;

    if (argc < 4) {
        app_puts("Usage: debug write <addr> <byte...>\n");
        return;
    }

    if (!app_parse_address_arg(argv[2], &address)) {
        app_puts("ERR: bad address\n");
        return;
    }

    dest = (unsigned char*)address;
    for (i = 3; i < (unsigned int)argc; i++) {
        if (!app_parse_hex_byte_arg(argv[i], &value)) {
            app_puts("ERR: bad byte\n");
            return;
        }
        dest[i - 3] = value;
    }

    app_puts("Wrote ");
    app_putc('$');
    app_put_hex16((unsigned int)(argc - 3));
    app_puts(" bytes at $");
    app_put_hex16(address);
    app_putc('\n');
}

static void debug_loadhex(void) {
    char line[APP_HEX_LINE_BUFFER];
    unsigned int bytes_loaded = 0;
    unsigned int entry_address = 0;
    unsigned char has_entry = 0;
    int status;

    app_puts("Paste Intel HEX, end with EOF record (:00000001FF)\n");

    while (1) {
        app_getline(line, APP_HEX_LINE_BUFFER);
        status = load_intel_hex_line(line, &bytes_loaded, &entry_address, &has_entry);

        if (status < 0) {
            app_puts("Load failed\n");
            return;
        }

        if (status > 0) {
            break;
        }
    }

    app_puts("Loaded ");
    app_putc('$');
    app_put_hex16(bytes_loaded);
    app_puts(" bytes");

    if (has_entry) {
        app_puts(" at $");
        app_put_hex16(entry_address);
    }

    app_putc('\n');
}

static void debug_run(int argc, char* argv[]) {
    unsigned int address;

    if (argc != 3) {
        app_puts("Usage: debug run <addr>\n");
        return;
    }

    if (!app_parse_address_arg(argv[2], &address)) {
        app_puts("ERR: bad address\n");
        return;
    }

    app_run_program(address);
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc < 2 || app_strcmp(argv[1], "help") == 0) {
        debug_help();
        return;
    }

    if (app_strcmp(argv[1], "dump") == 0) {
        debug_dump(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "fill") == 0) {
        debug_fill(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "write") == 0) {
        debug_write(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "reg") == 0) {
        if (argc != 2) {
            app_puts("Usage: debug reg\n");
            return;
        }
        app_platform_dump_registers();
        return;
    }
    if (app_strcmp(argv[1], "loadhex") == 0) {
        if (argc != 2) {
            app_puts("Usage: debug loadhex\n");
            return;
        }
        debug_loadhex();
        return;
    }
    if (app_strcmp(argv[1], "run") == 0) {
        debug_run(argc, argv);
        return;
    }

    app_puts("ERR: unknown debug command\n");
}
