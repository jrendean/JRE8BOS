#include "app_common.h"

#ifndef BANK_WINDOW_BASE
#define BANK_WINDOW_BASE 0x4000
#endif

#ifndef BANK_WINDOW_SIZE
#define BANK_WINDOW_SIZE 0x4000
#endif

#ifndef BANK_TOTAL_BANKS
#define BANK_TOTAL_BANKS 32
#endif

#ifndef BANK_HW_ENABLED
#define BANK_HW_ENABLED 0
#endif

static void bank_help(void) {
    app_puts("bank info\n");
    app_puts("bank select <bank>\n");
    app_puts("bank peek <bank> <offset> [len]\n");
    app_puts("bank poke <bank> <offset> <byte...>\n");
    app_puts("bank fill <byte> [bank]\n");
    app_puts("bank test [first] [count]\n");
}

static void bank_unavailable(void) {
    app_puts("ERR: bank hardware not enabled\n");
}

static unsigned char bank_parse_bank(const char* s, unsigned char* bank) {
    unsigned char value;

    if (!app_parse_number_u8_arg(s, &value)) {
        return 0;
    }

    if (value >= BANK_TOTAL_BANKS) {
        return 0;
    }

    *bank = value;
    return 1;
}

static unsigned char bank_parse_offset(const char* s, unsigned int* offset) {
    unsigned int value;

    if (!app_parse_address_arg(s, &value)) {
        return 0;
    }

    if (value >= BANK_WINDOW_SIZE) {
        return 0;
    }

    *offset = value;
    return 1;
}

static unsigned char bank_parse_count(const char* s, unsigned char* count) {
    unsigned char value;

    if (!app_parse_number_u8_arg(s, &value)) {
        return 0;
    }

    if (value == 0 || value > BANK_TOTAL_BANKS) {
        return 0;
    }

    *count = value;
    return 1;
}

static unsigned char bank_backend_select(unsigned char bank) {
#if BANK_HW_ENABLED && defined(BANK_SELECT_ADDR)
    *((volatile unsigned char*)BANK_SELECT_ADDR) = bank;
    return 1;
#else
    (void)bank;
    return 0;
#endif
}

static unsigned char bank_select_or_report(unsigned char bank) {
    if (!bank_backend_select(bank)) {
        bank_unavailable();
        return 0;
    }

    app_puts("Bank ");
    app_putc('$');
    app_put_hex8(bank);
    app_puts(" selected\n");
    return 1;
}

static void bank_info(void) {
    app_puts("window base: $");
    app_put_hex16(BANK_WINDOW_BASE);
    app_putc('\n');
    app_puts("window size: $");
    app_put_hex16(BANK_WINDOW_SIZE);
    app_putc('\n');
    app_puts("banks: $");
    app_put_hex8(BANK_TOTAL_BANKS);
    app_putc('\n');
    app_puts("backend: ");
#if BANK_HW_ENABLED
    app_puts("enabled\n");
#else
    app_puts("disabled\n");
#endif
}

static void bank_select_command(int argc, char* argv[]) {
    unsigned char bank;

    if (argc != 3) {
        app_puts("Usage: bank select <bank>\n");
        return;
    }

    if (!bank_parse_bank(argv[2], &bank)) {
        app_puts("ERR: bad bank\n");
        return;
    }

    bank_select_or_report(bank);
}

static void bank_peek(int argc, char* argv[]) {
    unsigned char bank;
    unsigned int offset;
    unsigned int length = 0x40;
    const unsigned char* source;

    if (argc < 4 || argc > 5) {
        app_puts("Usage: bank peek <bank> <offset> [len]\n");
        return;
    }

    if (!bank_parse_bank(argv[2], &bank)) {
        app_puts("ERR: bad bank\n");
        return;
    }

    if (!bank_parse_offset(argv[3], &offset)) {
        app_puts("ERR: bad offset\n");
        return;
    }

    if (argc == 5 && !app_parse_number_arg(argv[4], &length)) {
        app_puts("ERR: bad length ");
        app_puts(argv[4]);
        app_putc('\n');
        return;
    }

    if (length > (BANK_WINDOW_SIZE - offset)) {
        app_puts("ERR: length outside window\n");
        return;
    }

    if (!bank_select_or_report(bank)) {
        return;
    }

    source = (const unsigned char*)(BANK_WINDOW_BASE + offset);
    app_dump_memory_bytes(source, (unsigned int)(BANK_WINDOW_BASE + offset), length);
}

static void bank_poke(int argc, char* argv[]) {
    unsigned char bank;
    unsigned int offset;
    unsigned int i;
    unsigned char value;
    unsigned char* dest;

    if (argc < 5) {
        app_puts("Usage: bank poke <bank> <offset> <byte...>\n");
        return;
    }

    if (!bank_parse_bank(argv[2], &bank)) {
        app_puts("ERR: bad bank\n");
        return;
    }

    if (!bank_parse_offset(argv[3], &offset)) {
        app_puts("ERR: bad offset\n");
        return;
    }

    if ((unsigned int)(argc - 4) > (BANK_WINDOW_SIZE - offset)) {
        app_puts("ERR: data outside window\n");
        return;
    }

    if (!bank_select_or_report(bank)) {
        return;
    }

    dest = (unsigned char*)(BANK_WINDOW_BASE + offset);
    for (i = 4; i < (unsigned int)argc; i++) {
        if (!app_parse_hex_byte_arg(argv[i], &value)) {
            app_puts("ERR: bad byte ");
            app_puts(argv[i]);
            app_putc('\n');
            return;
        }
        dest[i - 4] = value;
    }

    app_puts("Wrote ");
    app_putc('$');
    app_put_hex16((unsigned int)(argc - 4));
    app_puts(" bytes at $");
    app_put_hex16((unsigned int)(BANK_WINDOW_BASE + offset));
    app_putc('\n');
}

static void bank_fill(int argc, char* argv[]) {
    unsigned char value;
    unsigned char bank = 0;
    unsigned int i;
    unsigned char* dest = (unsigned char*)BANK_WINDOW_BASE;

    if (argc < 3 || argc > 4) {
        app_puts("Usage: bank fill <byte> [bank]\n");
        return;
    }

    if (!app_parse_number_u8_arg(argv[2], &value)) {
        app_puts("ERR: bad byte ");
        app_puts(argv[2]);
        app_putc('\n');
        return;
    }

    if (argc == 4 && !bank_parse_bank(argv[3], &bank)) {
        app_puts("ERR: bad bank\n");
        return;
    }

    if (!bank_select_or_report(bank)) {
        return;
    }

    for (i = 0; i < BANK_WINDOW_SIZE; i++) {
        dest[i] = value;
    }

    app_puts("Filled bank ");
    app_putc('$');
    app_put_hex8(bank);
    app_putc('\n');
}

static void bank_test(int argc, char* argv[]) {
    unsigned char first = 0;
    unsigned char count = BANK_TOTAL_BANKS;
    unsigned char bank;
    unsigned char value;
    unsigned int i;
    unsigned char* dest = (unsigned char*)BANK_WINDOW_BASE;

    if (argc > 4) {
        app_puts("Usage: bank test [first] [count]\n");
        return;
    }

    if (argc >= 3 && !bank_parse_bank(argv[2], &first)) {
        app_puts("ERR: bad first bank\n");
        return;
    }

    if (argc >= 4 && !bank_parse_count(argv[3], &count)) {
        app_puts("ERR: bad count\n");
        return;
    }

    if ((unsigned int)first + count > BANK_TOTAL_BANKS) {
        app_puts("ERR: bank range outside RAM\n");
        return;
    }

    for (bank = first; bank < (unsigned char)(first + count); bank++) {
        if (!bank_select_or_report(bank)) {
            return;
        }

        value = (unsigned char)(bank ^ 0x5A);
        for (i = 0; i < BANK_WINDOW_SIZE; i++) {
            dest[i] = value;
        }
        for (i = 0; i < BANK_WINDOW_SIZE; i++) {
            if (dest[i] != value) {
                app_puts("FAIL bank ");
                app_putc('$');
                app_put_hex8(bank);
                app_puts(" offset $");
                app_put_hex16(i);
                app_putc('\n');
                return;
            }
        }
    }

    app_puts("PASS\n");
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc < 2 || app_strcmp(argv[1], "help") == 0) {
        bank_help();
        return;
    }

    if (app_strcmp(argv[1], "info") == 0) {
        if (argc != 2) {
            app_puts("Usage: bank info\n");
            return;
        }
        bank_info();
        return;
    }
    if (app_strcmp(argv[1], "select") == 0) {
        bank_select_command(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "peek") == 0) {
        bank_peek(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "poke") == 0) {
        bank_poke(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "fill") == 0) {
        bank_fill(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "test") == 0) {
        bank_test(argc, argv);
        return;
    }

    app_puts("ERR: unknown bank command\n");
}
