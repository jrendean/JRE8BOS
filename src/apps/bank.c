#include "app_common.h"

#ifndef BANK_WINDOW_BASE
#define BANK_WINDOW_BASE 0x4000
#endif

#ifndef BANK_WINDOW_SIZE
#define BANK_WINDOW_SIZE 0x4000
#endif

#define BANK_TOTAL_BANKS 32
#define BANK_FIRST_SAFE_BANK 4
#define BANK_VERIFY_OFFSETS 12
#define BANK_CONTROL_PORT 0x00

#if defined(_Z80)
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;
#endif

static void help(void) {
    app_puts("bank info\n");
    app_puts("bank select <bank>\n");
    app_puts("bank flat\n");
    app_puts("bank diag [first] [count] [offset]\n");
    app_puts("bank write [first] [count] [offset]\n");
    app_puts("bank verify [first] [count]\n");
    app_puts("bank test\n");
}

static unsigned char parse_bank(const char* s, unsigned char* bank) {
    unsigned char value;

    if (!app_parse_number_u8_arg(s, &value) || value >= BANK_TOTAL_BANKS) {
        app_puts("ERR: bad bank\n");
        return 0;
    }

    *bank = value;
    return 1;
}

static unsigned char parse_count(const char* s, unsigned char* count) {
    unsigned char value;

    if (!app_parse_number_u8_arg(s, &value) || value == 0 || value > BANK_TOTAL_BANKS) {
        app_puts("ERR: bad count\n");
        return 0;
    }

    *count = value;
    return 1;
}

static unsigned char parse_offset(const char* s, unsigned int* offset) {
    unsigned int value;

    if (!app_parse_address_arg(s, &value) || value >= BANK_WINDOW_SIZE) {
        app_puts("ERR: bad offset\n");
        return 0;
    }

    *offset = value;
    return 1;
}

static unsigned char control_value(unsigned char bank) {
    return (unsigned char)(0x40 | (unsigned char)(bank << 1));
}

static unsigned char pattern(unsigned char bank) {
    return (unsigned char)(bank ^ 0x5A);
}

static unsigned int verify_offset(unsigned char index) {
    switch (index) {
        case 0: return 0x0000;
        case 1: return 0x0001;
        case 2: return 0x0010;
        case 3: return 0x00FF;
        case 4: return 0x0100;
        case 5: return 0x0FFF;
        case 6: return 0x1000;
        case 7: return 0x1FFF;
        case 8: return 0x2000;
        case 9: return 0x2FFF;
        case 10: return 0x3000;
        default: return 0x3FFF;
    }
}

static unsigned char verify_pattern(unsigned char bank, unsigned char offset_index) {
    return (unsigned char)(0xA5 ^ bank ^ (unsigned char)(offset_index * 0x13));
}

static void write_control(unsigned char value) {
#if defined(_Z80)
    unsigned int port_and_value = ((unsigned int)BANK_CONTROL_PORT << 8) | value;

    z80_io_write_asm(port_and_value);
#else
    (void)value;
#endif
}

static void select_bank_raw(unsigned char bank) {
    write_control(control_value(bank));
}

static void flat_raw(void) {
    write_control(0x01);
}

static void print_value(const char* label, unsigned char value) {
    app_puts(label);
    app_putc('$');
    app_put_hex8(value);
}

static void read_scan(unsigned char first, unsigned char count, unsigned int offset) {
    volatile unsigned char* p = (volatile unsigned char*)(BANK_WINDOW_BASE + offset);
    unsigned char bank;
    unsigned char last = (unsigned char)(first + count);

    flat_raw();
    print_value("flat ", *p);
    app_putc('\n');

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        app_puts("b");
        app_put_hex8(bank);
        app_putc(' ');
        app_put_hex8(*p);
        app_putc((bank & 0x03) == 0x03 ? '\n' : ' ');
    }

    flat_raw();
}

static unsigned char write_scan(unsigned char first, unsigned char count, unsigned int offset) {
    volatile unsigned char* p = (volatile unsigned char*)(BANK_WINDOW_BASE + offset);
    unsigned char bank;
    unsigned char last = (unsigned char)(first + count);
    unsigned char old_values[BANK_TOTAL_BANKS];
    unsigned char fail_count = 0;

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        old_values[bank] = *p;
    }

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        *p = pattern(bank);
        app_putc('W');
        app_put_hex8(bank);
        app_putc(' ');
    }
    app_putc('\n');

    for (bank = first; bank < last; bank++) {
        unsigned char got;
        unsigned char want = pattern(bank);

        select_bank_raw(bank);
        got = *p;
        app_puts("b");
        app_put_hex8(bank);
        if (got == want) {
            app_puts(" PASS");
        } else {
            fail_count++;
            app_puts(" FAIL got $");
            app_put_hex8(got);
            app_puts(" want $");
            app_put_hex8(want);
        }
        app_putc('\n');
    }

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        *p = old_values[bank];
    }
    flat_raw();

    if (fail_count == 0) {
        app_puts("PASS\n");
    } else {
        app_puts("FAIL count $");
        app_put_hex8(fail_count);
        app_putc('\n');
    }

    return (unsigned char)(fail_count == 0);
}

static unsigned char verify_scan(unsigned char first, unsigned char count) {
    unsigned char old_values[BANK_TOTAL_BANKS * BANK_VERIFY_OFFSETS];
    unsigned char bank;
    unsigned char offset_index;
    unsigned char last = (unsigned char)(first + count);
    unsigned char fail_count = 0;

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            volatile unsigned char* p =
                (volatile unsigned char*)(BANK_WINDOW_BASE + verify_offset(offset_index));
            old_values[(bank * BANK_VERIFY_OFFSETS) + offset_index] = *p;
        }
    }

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            volatile unsigned char* p =
                (volatile unsigned char*)(BANK_WINDOW_BASE + verify_offset(offset_index));
            *p = verify_pattern(bank, offset_index);
        }
        app_putc('W');
        app_put_hex8(bank);
        app_putc(' ');
    }
    app_putc('\n');

    for (bank = first; bank < last; bank++) {
        unsigned char bank_ok = 1;

        select_bank_raw(bank);
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            volatile unsigned char* p =
                (volatile unsigned char*)(BANK_WINDOW_BASE + verify_offset(offset_index));
            unsigned char got = *p;
            unsigned char want = verify_pattern(bank, offset_index);

            if (got != want) {
                if (bank_ok) {
                    app_puts("b");
                    app_put_hex8(bank);
                    app_puts(" FAIL");
                }
                bank_ok = 0;
                fail_count++;
                app_puts(" off $");
                app_put_hex16(verify_offset(offset_index));
                app_puts(" got $");
                app_put_hex8(got);
                app_puts(" want $");
                app_put_hex8(want);
            }
        }
        if (bank_ok) {
            app_puts("b");
            app_put_hex8(bank);
            app_puts(" PASS");
        }
        app_putc('\n');
    }

    for (bank = first; bank < last; bank++) {
        select_bank_raw(bank);
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            volatile unsigned char* p =
                (volatile unsigned char*)(BANK_WINDOW_BASE + verify_offset(offset_index));
            *p = old_values[(bank * BANK_VERIFY_OFFSETS) + offset_index];
        }
    }
    flat_raw();

    if (fail_count == 0) {
        app_puts("PASS\n");
    } else {
        app_puts("FAIL count $");
        app_put_hex8(fail_count);
        app_putc('\n');
    }

    return (unsigned char)(fail_count == 0);
}

static void info(void) {
    app_puts("window base: $");
    app_put_hex16(BANK_WINDOW_BASE);
    app_putc('\n');
    app_puts("window size: $");
    app_put_hex16(BANK_WINDOW_SIZE);
    app_putc('\n');
    app_puts("banks: $");
    app_put_hex8(BANK_TOTAL_BANKS);
    app_putc('\n');
    app_puts("backend: z80 cpld diag\n");
    app_puts("control: OUT ($00), D0=ROM/flat D1-D5=bank D6=diag\n");
    app_puts("note: app must stay below $4000 while window active\n");
    app_puts("diag: read-only; default banks $04-$1F\n");
    app_puts("verify: multi-offset write/read/restore\n");
}

static void select_cmd(int argc, char* argv[]) {
    unsigned char bank;

    if (argc != 3) {
        app_puts("Usage: bank select <bank>\n");
        return;
    }
    if (!parse_bank(argv[2], &bank)) {
        return;
    }

    select_bank_raw(bank);
    app_puts("Bank $");
    app_put_hex8(bank);
    app_puts(" control $");
    app_put_hex8(control_value(bank));
    app_putc('\n');
}

static void flat_cmd(int argc) {
    if (argc != 2) {
        app_puts("Usage: bank flat\n");
        return;
    }

    flat_raw();
    app_puts("Bank window disabled\n");
}

static void diag_cmd(int argc, char* argv[]) {
    unsigned char first = BANK_FIRST_SAFE_BANK;
    unsigned char count = (unsigned char)(BANK_TOTAL_BANKS - BANK_FIRST_SAFE_BANK);
    unsigned int offset = 0;

    if (argc > 5) {
        app_puts("Usage: bank diag [first] [count] [offset]\n");
        return;
    }
    if (argc >= 3 && !parse_bank(argv[2], &first)) {
        return;
    }
    if (argc >= 4 && !parse_count(argv[3], &count)) {
        return;
    }
    if (argc >= 5 && !parse_offset(argv[4], &offset)) {
        return;
    }
    if ((unsigned int)first + count > BANK_TOTAL_BANKS) {
        app_puts("ERR: bank range\n");
        return;
    }

    read_scan(first, count, offset);
}

static void write_cmd(int argc, char* argv[]) {
    unsigned char first = BANK_FIRST_SAFE_BANK;
    unsigned char count = (unsigned char)(BANK_TOTAL_BANKS - BANK_FIRST_SAFE_BANK);
    unsigned int offset = 0;

    if (argc > 5) {
        app_puts("Usage: bank write [first] [count] [offset]\n");
        return;
    }
    if (argc >= 3 && !parse_bank(argv[2], &first)) {
        return;
    }
    if (argc >= 4 && !parse_count(argv[3], &count)) {
        return;
    }
    if (argc >= 5 && !parse_offset(argv[4], &offset)) {
        return;
    }
    if ((unsigned int)first + count > BANK_TOTAL_BANKS) {
        app_puts("ERR: bank range\n");
        return;
    }

    (void)write_scan(first, count, offset);
}

static void verify_cmd(int argc, char* argv[]) {
    unsigned char first = BANK_FIRST_SAFE_BANK;
    unsigned char count = (unsigned char)(BANK_TOTAL_BANKS - BANK_FIRST_SAFE_BANK);

    if (argc > 4) {
        app_puts("Usage: bank verify [first] [count]\n");
        return;
    }
    if (argc >= 3 && !parse_bank(argv[2], &first)) {
        return;
    }
    if (argc >= 4 && !parse_count(argv[3], &count)) {
        return;
    }
    if ((unsigned int)first + count > BANK_TOTAL_BANKS) {
        app_puts("ERR: bank range\n");
        return;
    }

    (void)verify_scan(first, count);
}

static void test_cmd(int argc, char* argv[]) {
    (void)argv;

    if (argc != 2) {
        app_puts("Usage: bank test\n");
        return;
    }

    app_puts("ERR: write test disabled in wiring diag build\n");
    app_puts("Use bank diag first; bank write is the explicit write probe\n");
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);

    if (argc < 2 || app_strcmp(argv[1], "help") == 0) {
        help();
        return;
    }
    if (app_strcmp(argv[1], "info") == 0) {
        info();
        return;
    }
    if (app_strcmp(argv[1], "select") == 0) {
        select_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "flat") == 0) {
        flat_cmd(argc);
        return;
    }
    if (app_strcmp(argv[1], "diag") == 0) {
        diag_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "write") == 0) {
        write_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "verify") == 0) {
        verify_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "test") == 0) {
        test_cmd(argc, argv);
        return;
    }

    app_puts("ERR: unknown bank command\n");
}
