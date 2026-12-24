#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_control.h"
#include "app_platform_bank.h"

#define BANK_WINDOW_BASE MEMORY_BANK_WINDOW_BASE
#define BANK_WINDOW_SIZE MEMORY_BANK_WINDOW_SIZE
#define BANK_TOTAL_BANKS MEMORY_BANK_TOTAL_BANKS
#define BANK_VERIFY_OFFSETS 12
#define BANK_LOAD_CHUNK_SIZE 0x1000
#define BANK_DUMP_DEFAULT_LEN 0x0100
#define BANK_DUMP_LINE_SIZE 16
#define BANK_LOAD_MAX_BANKS MEMORY_BANK_OBJECT_MAX_BANKS

static unsigned char bank_old_values[BANK_TOTAL_BANKS * BANK_VERIFY_OFFSETS];

static void help(void) {
    app_puts("bank info\n");
    app_puts("bank select <bank>\n");
    app_puts("bank pool\n");
    app_puts("bank alloc\n");
    app_puts("bank free <bank>\n");
    app_puts("bank list\n");
    app_puts("bank release <id>\n");
    app_puts("bank flat\n");
    app_puts("bank diag [first] [count] [offset]\n");
    app_puts("bank write [first] [count] [offset]\n");
    app_puts("bank verify [first] [count]\n");
    app_puts("bank test\n");
    app_puts("bank load <file> [bank]\n");
    app_puts("bank dump <bank> [offset] [len]\n");
    app_puts("bank odump <id> [offset] [len]\n");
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

static void flat_raw(void) {
    app_platform_bank_flat();
}

static unsigned char require_backend(void) {
    memory_bank_info_t info;
    unsigned char platform_status;

    app_mem_bank_get_info(&info);
    platform_status = app_platform_bank_select(MEMORY_BANK_APP_FIRST_BANK);
    if (!info.supported || platform_status == MEMORY_BANK_UNSUPPORTED) {
        app_puts("ERR: bank backend unsupported\n");
        return 0;
    }

    return 1;
}

static unsigned char app_bank_last(void) {
    return (unsigned char)(MEMORY_BANK_APP_FIRST_BANK + MEMORY_BANK_APP_BANK_COUNT - 1);
}

static unsigned char bank_is_app_bank(unsigned char bank) {
    return (unsigned char)(bank >= MEMORY_BANK_APP_FIRST_BANK && bank <= app_bank_last());
}

static void print_bank_status(unsigned char status);

static unsigned char require_app_bank(unsigned char bank) {
    if (!bank_is_app_bank(bank)) {
        app_puts("ERR: app bank range $");
        app_put_hex8(MEMORY_BANK_APP_FIRST_BANK);
        app_putc('-');
        app_putc('$');
        app_put_hex8(app_bank_last());
        app_putc('\n');
        return 0;
    }

    return 1;
}

static unsigned char require_unallocated_range(unsigned char first, unsigned char count) {
    unsigned char bank;

    for (bank = first; bank < (unsigned char)(first + count); bank++) {
        unsigned char allocated;
        unsigned char status = app_mem_bank_is_allocated(bank, &allocated);

        if (status != MEMORY_BANK_OK) {
            app_puts("ERR: bank $");
            app_put_hex8(bank);
            app_putc(' ');
            print_bank_status(status);
            app_putc('\n');
            return 0;
        }
        if (allocated) {
            app_puts("ERR: bank $");
            app_put_hex8(bank);
            app_puts(" allocated\n");
            return 0;
        }
    }

    return 1;
}

static void print_bank_status(unsigned char status) {
    switch (status) {
        case MEMORY_BANK_OK:
            app_puts("ok");
            break;
        case MEMORY_BANK_UNSUPPORTED:
            app_puts("unsupported");
            break;
        case MEMORY_BANK_RESERVED:
            app_puts("reserved");
            break;
        case MEMORY_BANK_NO_FREE:
            app_puts("full");
            break;
        case MEMORY_BANK_NOT_FOUND:
            app_puts("missing");
            break;
        case MEMORY_BANK_IN_USE:
            app_puts("owned");
            break;
        case MEMORY_BANK_BAD_RANGE:
        default:
            app_puts("range");
            break;
    }
}

static void bank_print_banks(const unsigned char* banks, unsigned char bank_count) {
    unsigned char i;

    app_puts(" banks");
    for (i = 0; i < bank_count; i++) {
        app_puts(" $");
        app_put_hex8(banks[i]);
    }
    app_putc('\n');
}

static void print_fat_error(const char* command, const char* target, fat_status_t status) {
    app_puts(command);
    app_puts(": ");
    app_puts(target);
    app_putc(' ');
    switch (status) {
        case FAT_ERR_NOTFOUND:
            app_puts("notfound");
            break;
        case FAT_ERR_READ:
            app_puts("read");
            break;
        case FAT_ERR_MEDIA:
            app_puts("media");
            break;
        case FAT_ERR_DENIED:
            app_puts("denied");
            break;
        case FAT_ERR_FORMAT:
        default:
            app_puts("format");
            break;
    }
    app_putc('\n');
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

static void print_value(const char* label, unsigned char value) {
    app_puts(label);
    app_putc('$');
    app_put_hex8(value);
}

static void read_scan(unsigned char first, unsigned char count, unsigned int offset) {
    volatile unsigned char* p = (volatile unsigned char*)(BANK_WINDOW_BASE + offset);
    unsigned char bank;
    unsigned char last = (unsigned char)(first + count);
    unsigned char value;

    flat_raw();
    print_value("flat ", *p);
    app_putc('\n');

    for (bank = first; bank < last; bank++) {
        app_puts("b");
        app_put_hex8(bank);
        app_putc(' ');
        {
            unsigned char status = app_platform_bank_read_byte(bank, offset, &value);

            if (status == MEMORY_BANK_OK) {
                app_put_hex8(value);
            } else {
                print_bank_status(status);
            }
        }
        app_putc((bank & 0x03) == 0x03 ? '\n' : ' ');
    }

    flat_raw();
}

static unsigned char write_scan(unsigned char first, unsigned char count, unsigned int offset) {
    unsigned char bank;
    unsigned char last = (unsigned char)(first + count);
    unsigned char fail_count = 0;

    for (bank = first; bank < last; bank++) {
        if (app_platform_bank_read_byte(bank, offset, &bank_old_values[bank]) != MEMORY_BANK_OK) {
            app_puts("ERR: read failed\n");
            flat_raw();
            return 0;
        }
    }

    for (bank = first; bank < last; bank++) {
        if (app_platform_bank_write_byte(bank, offset, pattern(bank)) != MEMORY_BANK_OK) {
            app_puts("ERR: write failed\n");
            flat_raw();
            return 0;
        }
        app_putc('W');
        app_put_hex8(bank);
        app_putc(' ');
    }
    app_putc('\n');

    for (bank = first; bank < last; bank++) {
        unsigned char got;
        unsigned char want = pattern(bank);

        if (app_platform_bank_read_byte(bank, offset, &got) != MEMORY_BANK_OK) {
            app_puts("ERR: read failed\n");
            flat_raw();
            return 0;
        }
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
        (void)app_platform_bank_write_byte(bank, offset, bank_old_values[bank]);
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
    unsigned char bank;
    unsigned char offset_index;
    unsigned char last = (unsigned char)(first + count);
    unsigned int fail_count = 0;

    for (bank = first; bank < last; bank++) {
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            if (app_platform_bank_read_byte(bank,
                                       verify_offset(offset_index),
                                       &bank_old_values[(bank * BANK_VERIFY_OFFSETS) + offset_index])
                    != MEMORY_BANK_OK) {
                app_puts("ERR: read failed\n");
                flat_raw();
                return 0;
            }
        }
    }

    for (bank = first; bank < last; bank++) {
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            if (app_platform_bank_write_byte(bank,
                                        verify_offset(offset_index),
                                        verify_pattern(bank, offset_index))
                    != MEMORY_BANK_OK) {
                app_puts("ERR: write failed\n");
                flat_raw();
                return 0;
            }
        }
        app_putc('W');
        app_put_hex8(bank);
        app_putc(' ');
    }
    app_putc('\n');

    for (bank = first; bank < last; bank++) {
        unsigned char bank_ok = 1;

        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            unsigned char got;
            unsigned char want = verify_pattern(bank, offset_index);

                if (app_platform_bank_read_byte(bank, verify_offset(offset_index), &got) != MEMORY_BANK_OK) {
                app_puts("ERR: read failed\n");
                flat_raw();
                return 0;
            }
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
        for (offset_index = 0; offset_index < BANK_VERIFY_OFFSETS; offset_index++) {
            (void)app_platform_bank_write_byte(bank,
                                          verify_offset(offset_index),
                                          bank_old_values[(bank * BANK_VERIFY_OFFSETS) + offset_index]);
        }
    }
    flat_raw();

    if (fail_count == 0) {
        app_puts("PASS\n");
    } else {
        app_puts("FAIL count $");
        app_put_hex16(fail_count);
        app_putc('\n');
    }

    return (unsigned char)(fail_count == 0);
}

static void bank_free_loaded_banks(unsigned char* banks, unsigned char bank_count) {
    unsigned char i;

    for (i = 0; i < bank_count; i++) {
        (void)app_mem_bank_free(banks[i]);
    }
}

static void bank_load_progress(unsigned int total) {
    if ((total & 0x01FF) == 0) {
        app_putc('.');
    }
}

static unsigned char bank_load_file(const char* filename, unsigned char start_bank) {
    unsigned char handle;
    unsigned int total = 0;
    unsigned int bytes_read;
    unsigned char bank;
    unsigned int offset;
    unsigned int chunk;
    fat_status_t status;

    status = app_file_open_read(filename, &handle);
    if (status != FAT_OK) {
        print_fat_error("BANK LOAD", filename, status);
        return 0;
    }

    app_puts("Loading ");
    app_puts(filename);
    app_putc(' ');

    while (1) {
        bank = (unsigned char)(start_bank + (unsigned char)(total >> 14));
        if (app_control_poll_abort()) {
            app_file_close(handle);
            app_puts("\nBANK LOAD: aborted (partial raw data retained)\n");
            return 0;
        }
        offset = (unsigned int)(total & 0x3FFF);
        chunk = (unsigned int)(BANK_WINDOW_SIZE - offset);
        if (chunk > BANK_LOAD_CHUNK_SIZE) {
            chunk = BANK_LOAD_CHUNK_SIZE;
        }
        if (!bank_is_app_bank(bank)) {
            app_file_close(handle);
            app_puts("BANK LOAD: range at $");
            app_put_hex16(total);
            app_putc('\n');
            return 0;
        }

        status = app_platform_bank_file_read(bank, offset, handle, chunk, &bytes_read);
        if (status != FAT_OK) {
            app_file_close(handle);
            print_fat_error("BANK LOAD", filename, status);
            return 0;
        }
        if (bytes_read == 0) {
            break;
        }

        if (bytes_read > (unsigned int)(0xFFFF - total)) {
            app_file_close(handle);
            app_puts("BANK LOAD: file too large\n");
            return 0;
        }
        total = (unsigned int)(total + bytes_read);
        bank_load_progress(total);
    }

    app_file_close(handle);
    app_putc('\n');
    app_puts("Loaded ");
    app_put_dec16(total);
    app_puts(" bytes at bank $");
    app_put_hex8(start_bank);
    app_putc('\n');
    return 1;
}

static unsigned char bank_load_file_allocated(const char* filename) {
    unsigned char handle;
    unsigned char banks[BANK_LOAD_MAX_BANKS];
    unsigned char bank_count = 0;
    unsigned int total = 0;
    unsigned int bytes_read;
    unsigned char bank_index;
    unsigned int offset;
    unsigned int chunk;
    unsigned char allocated_for_read;
    fat_status_t status;
    unsigned char object_id;
    unsigned char object_status;

    status = app_file_open_read(filename, &handle);
    if (status != FAT_OK) {
        print_fat_error("BANK LOAD", filename, status);
        return 0;
    }

    app_puts("Loading ");
    app_puts(filename);
    app_putc(' ');

    while (1) {
        bank_index = (unsigned char)(total >> 14);
        if (app_control_poll_abort()) {
            app_file_close(handle);
            bank_free_loaded_banks(banks, bank_count);
            app_puts("\nBANK LOAD: aborted\n");
            return 0;
        }
        allocated_for_read = 0;
        while (bank_count <= bank_index) {
            unsigned char bank_status;

            bank_status = bank_count >= BANK_LOAD_MAX_BANKS ?
                          MEMORY_BANK_BAD_RANGE : app_mem_bank_alloc(&banks[bank_count]);
            if (bank_status != MEMORY_BANK_OK) {
                /* EOF needs no extra bank, including an empty file/full pool.
                 * Scratch is fixed stack memory; retain no partial object if
                 * the probe finds more data or encounters an I/O error. */
                status = app_file_read(handle, &allocated_for_read, 1, &bytes_read);
                if (status == FAT_OK && bytes_read == 0) goto loaded;
                app_file_close(handle);
                bank_free_loaded_banks(banks, bank_count);
                if (status != FAT_OK) print_fat_error("BANK LOAD", filename, status);
                else {
                    app_puts("BANK LOAD: ");
                    print_bank_status(bank_status);
                    app_putc('\n');
                }
                return 0;
            }
            bank_count++;
            allocated_for_read = 1;
        }
        offset = (unsigned int)(total & 0x3FFF);
        chunk = (unsigned int)(BANK_WINDOW_SIZE - offset);
        if (chunk > BANK_LOAD_CHUNK_SIZE) {
            chunk = BANK_LOAD_CHUNK_SIZE;
        }
        status = app_platform_bank_file_read(banks[bank_index], offset, handle, chunk, &bytes_read);
        if (status != FAT_OK) {
            app_file_close(handle);
            bank_free_loaded_banks(banks, bank_count);
            print_fat_error("BANK LOAD", filename, status);
            return 0;
        }
        if (bytes_read == 0) {
            if (allocated_for_read) {
                bank_count--;
                (void)app_mem_bank_free(banks[bank_count]);
            }
            break;
        }

        if (bytes_read > (unsigned int)(0xFFFF - total)) {
            app_file_close(handle);
            bank_free_loaded_banks(banks, bank_count);
            app_puts("BANK LOAD: file too large\n");
            return 0;
        }
        total = (unsigned int)(total + bytes_read);
        bank_load_progress(total);
    }

loaded:
    app_file_close(handle);
    app_putc('\n');
    object_status = app_mem_bank_object_register(filename,
                                                 total,
                                                 banks,
                                                 bank_count,
                                                 &object_id);
    if (object_status != MEMORY_BANK_OK) {
        bank_free_loaded_banks(banks, bank_count);
        app_puts("BANK LOAD: catalog ");
        print_bank_status(object_status);
        app_putc('\n');
        return 0;
    }

    app_puts("Loaded ");
    app_put_dec16(total);
    app_puts(" bytes object $");
    app_put_hex8(object_id);
    bank_print_banks(banks, bank_count);
    return 1;
}

static void dump_bank_line(unsigned char bank, unsigned int offset, unsigned char count) {
    unsigned char values[BANK_DUMP_LINE_SIZE];
    unsigned int bytes_read;
    unsigned char status;
    unsigned char i;

    app_putc('$');
    app_put_hex8(bank);
    app_putc(':');
    app_put_hex16(offset);
    app_puts(":");

    status = app_platform_bank_read(bank, offset, values, count, &bytes_read);
    if (status == MEMORY_BANK_OK) {
        count = (unsigned char)bytes_read;
    } else {
        count = 0;
    }

    for (i = 0; i < count; i++) {
        app_putc(' ');
        app_put_hex8(values[i]);
    }
    while (i < BANK_DUMP_LINE_SIZE) {
        app_puts("   ");
        i++;
    }

    app_puts("  |");
    for (i = 0; i < count; i++) {
        unsigned char value = values[i];

        app_putc((char)((value >= 32 && value <= 126) ? value : '.'));
    }
    app_puts("|\n");
}

static void dump_bank_bytes(unsigned char bank, unsigned int offset, unsigned int length) {
    while (length != 0) {
        unsigned char line_count = BANK_DUMP_LINE_SIZE;

        if ((unsigned int)(BANK_WINDOW_SIZE - offset) < line_count) {
            line_count = (unsigned char)(BANK_WINDOW_SIZE - offset);
        }
        if (length < line_count) {
            line_count = (unsigned char)length;
        }
        if (line_count == 0) {
            break;
        }

        dump_bank_line(bank, offset, line_count);
        offset = (unsigned int)(offset + line_count);
        length = (unsigned int)(length - line_count);
    }
}

static void dump_object_line(unsigned char object_id, unsigned int offset, unsigned char count) {
    unsigned char values[BANK_DUMP_LINE_SIZE];
    unsigned char i;
    unsigned char ok = 1;

    app_putc('$');
    app_put_hex8(object_id);
    app_putc(':');
    app_put_hex16(offset);
    app_puts(":");

    {
        unsigned int bytes_read;
        unsigned char status = app_mem_bank_object_read(object_id,
                                                       offset,
                                                       values,
                                                       count,
                                                       &bytes_read);

        if (status == MEMORY_BANK_OK) {
            count = (unsigned char)bytes_read;
        } else {
            ok = 0;
        }
    }

    for (i = 0; i < count; i++) {
        app_putc(' ');
        if (ok) {
            app_put_hex8(values[i]);
        } else {
            app_puts("??");
        }
    }
    while (i < BANK_DUMP_LINE_SIZE) {
        app_puts("   ");
        i++;
    }

    app_puts("  |");
    for (i = 0; i < count; i++) {
        unsigned char value = ok ? values[i] : 0;

        app_putc((char)(ok && value >= 32 && value <= 126 ? value : '.'));
    }
    app_puts("|\n");
}

static void dump_object_bytes(unsigned char object_id, unsigned int offset, unsigned int length) {
    while (length != 0) {
        unsigned char line_count = BANK_DUMP_LINE_SIZE;

        if (length < line_count) {
            line_count = (unsigned char)length;
        }
        dump_object_line(object_id, offset, line_count);
        offset = (unsigned int)(offset + line_count);
        length = (unsigned int)(length - line_count);
    }
}

static void info(void) {
    memory_bank_info_t info;

    app_mem_bank_get_info(&info);
    app_puts("window base: $");
    app_put_hex16(info.window_base);
    app_putc('\n');
    app_puts("window size: $");
    app_put_hex16(info.window_size);
    app_putc('\n');
    app_puts("banks: $");
    app_put_hex8(info.total_banks);
    app_putc('\n');
    app_puts("first safe bank: $");
    app_put_hex8(info.first_safe_bank);
    app_putc('\n');
    app_puts("os banks: $");
    app_put_hex8(info.os_first_bank);
    app_putc('-');
    app_putc('$');
    app_put_hex8((unsigned char)(info.os_first_bank + info.os_bank_count - 1));
    app_putc('\n');
    app_puts("app banks: $");
    app_put_hex8(info.app_first_bank);
    app_putc('-');
    app_putc('$');
    app_put_hex8((unsigned char)(info.app_first_bank + info.app_bank_count - 1));
    app_putc('\n');
    app_puts("backend: ");
    app_puts(info.supported ? "enabled\n" : "unsupported\n");
    app_puts("control: OUT ($00), D0=ROM D1-D5=bank D6=window\n");
    app_puts("note: OS restores flat window after byte ops and app exit\n");
    app_puts("select: policy check only; does not leave window mapped\n");
    app_puts("pool: OS-owned app-bank allocation bitmap, no auto-clear\n");
    app_puts("load: no bank arg allocates banks; bank arg is raw target\n");
    app_puts("objects: 4 volatile load slots, max 4 banks each\n");
    app_puts("diag: read-only; default banks app range\n");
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
    if (!require_backend()) {
        return;
    }

    {
        unsigned char status = app_platform_bank_select(bank);

        app_puts("Bank $");
        app_put_hex8(bank);
        app_putc(' ');
        print_bank_status(status);
        app_puts(" (not mapped)");
        app_putc('\n');
    }
}

static void flat_cmd(int argc) {
    if (argc != 2) {
        app_puts("Usage: bank flat\n");
        return;
    }

    flat_raw();
    app_puts("Bank window disabled\n");
}

static void pool_cmd(int argc) {
    unsigned char bank;

    if (argc != 2) {
        app_puts("Usage: bank pool\n");
        return;
    }
    if (!require_backend()) {
        return;
    }

    for (bank = MEMORY_BANK_APP_FIRST_BANK; bank <= app_bank_last(); bank++) {
        unsigned char allocated;
        unsigned char status = app_mem_bank_is_allocated(bank, &allocated);

        app_puts("b");
        app_put_hex8(bank);
        app_putc(' ');
        if (status == MEMORY_BANK_OK) {
            app_puts(allocated ? "used" : "free");
        } else {
            print_bank_status(status);
        }
        app_putc((bank & 0x03) == 0x03 ? '\n' : ' ');
    }
}

static void alloc_cmd(int argc) {
    unsigned char bank;
    unsigned char status;

    if (argc != 2) {
        app_puts("Usage: bank alloc\n");
        return;
    }

    status = app_mem_bank_alloc(&bank);
    if (status == MEMORY_BANK_OK) {
        app_puts("Allocated bank $");
        app_put_hex8(bank);
        app_putc('\n');
    } else {
        app_puts("Alloc ");
        print_bank_status(status);
        app_putc('\n');
    }
}

static void free_cmd(int argc, char* argv[]) {
    unsigned char bank;
    unsigned char status;

    if (argc != 3) {
        app_puts("Usage: bank free <bank>\n");
        return;
    }
    if (!parse_bank(argv[2], &bank)) {
        return;
    }

    status = app_mem_bank_free(bank);
    app_puts("Free $");
    app_put_hex8(bank);
    app_putc(' ');
    print_bank_status(status);
    app_putc('\n');
}

static void list_cmd(int argc) {
    unsigned char i;
    unsigned char any = 0;

    if (argc != 2) {
        app_puts("Usage: bank list\n");
        return;
    }
    if (!require_backend()) {
        return;
    }

    for (i = 0; i < MEMORY_BANK_OBJECT_MAX; i++) {
        memory_bank_object_info_t object;
        unsigned char status = app_mem_bank_object_get(i, &object);

        if (status == MEMORY_BANK_NOT_FOUND) {
            continue;
        }
        if (status != MEMORY_BANK_OK) {
            app_puts("Object $");
            app_put_hex8(i);
            app_putc(' ');
            print_bank_status(status);
            app_putc('\n');
            continue;
        }

        any = 1;
        app_putc('$');
        app_put_hex8(object.id);
        app_putc(' ');
        app_puts(object.name);
        app_putc(' ');
        app_put_dec16(object.size);
        bank_print_banks(object.banks, object.bank_count);
    }

    if (!any) {
        app_puts("(empty)\n");
    }
}

static void release_cmd(int argc, char* argv[]) {
    unsigned char object_id;
    unsigned char status;

    if (argc != 3) {
        app_puts("Usage: bank release <id>\n");
        return;
    }
    if (!app_parse_number_u8_arg(argv[2], &object_id)) {
        app_puts("ERR: bad id\n");
        return;
    }
    if (!require_backend()) {
        return;
    }

    status = app_mem_bank_object_release(object_id);
    app_puts("Release $");
    app_put_hex8(object_id);
    app_putc(' ');
    print_bank_status(status);
    app_putc('\n');
}

static void diag_cmd(int argc, char* argv[]) {
    unsigned char first = MEMORY_BANK_APP_FIRST_BANK;
    unsigned char count = MEMORY_BANK_APP_BANK_COUNT;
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
    if (!require_backend()) {
        return;
    }

    read_scan(first, count, offset);
}

static void write_cmd(int argc, char* argv[]) {
    unsigned char first = MEMORY_BANK_APP_FIRST_BANK;
    unsigned char count = MEMORY_BANK_APP_BANK_COUNT;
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
    if (!require_backend()) {
        return;
    }
    if (!require_unallocated_range(first, count)) {
        return;
    }

    (void)write_scan(first, count, offset);
}

static void verify_cmd(int argc, char* argv[]) {
    unsigned char first = MEMORY_BANK_APP_FIRST_BANK;
    unsigned char count = MEMORY_BANK_APP_BANK_COUNT;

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
    if (!require_backend()) {
        return;
    }
    if (!require_unallocated_range(first, count)) {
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
    if (!require_backend()) {
        return;
    }
    if (!require_unallocated_range(MEMORY_BANK_APP_FIRST_BANK,
                                   MEMORY_BANK_APP_BANK_COUNT)) {
        return;
    }

    (void)verify_scan(MEMORY_BANK_APP_FIRST_BANK, MEMORY_BANK_APP_BANK_COUNT);
}

static void load_cmd(int argc, char* argv[]) {
    if (argc < 3 || argc > 4) {
        app_puts("Usage: bank load <file> [bank]\n");
        return;
    }
    if (!require_backend()) {
        return;
    }

    if (argc == 3) {
        (void)bank_load_file_allocated(argv[2]);
    } else {
        unsigned char bank;

        if (!parse_bank(argv[3], &bank) || !require_app_bank(bank)) {
            return;
        }
        (void)bank_load_file(argv[2], bank);
    }
}

static void dump_cmd(int argc, char* argv[]) {
    unsigned char bank;
    unsigned int offset = 0;
    unsigned int length = BANK_DUMP_DEFAULT_LEN;

    if (argc < 3 || argc > 5) {
        app_puts("Usage: bank dump <bank> [offset] [len]\n");
        return;
    }
    if (!parse_bank(argv[2], &bank)) {
        return;
    }
    if (argc >= 4 && !parse_offset(argv[3], &offset)) {
        return;
    }
    if (argc >= 5 && !app_parse_number_arg(argv[4], &length)) {
        app_puts("ERR: bad length\n");
        return;
    }
    if (length > (unsigned int)(BANK_WINDOW_SIZE - offset)) {
        app_puts("ERR: length range\n");
        return;
    }
    if (!require_backend() || !require_app_bank(bank)) {
        return;
    }

    dump_bank_bytes(bank, offset, length);
}

static void odump_cmd(int argc, char* argv[]) {
    unsigned char object_id;
    unsigned int offset = 0;
    unsigned int length = BANK_DUMP_DEFAULT_LEN;
    memory_bank_object_info_t object;
    unsigned char status;

    if (argc < 3 || argc > 5) {
        app_puts("Usage: bank odump <id> [offset] [len]\n");
        return;
    }
    if (!app_parse_number_u8_arg(argv[2], &object_id)) {
        app_puts("ERR: bad id\n");
        return;
    }
    if (argc >= 4 && !app_parse_number_arg(argv[3], &offset)) {
        app_puts("ERR: bad offset\n");
        return;
    }
    if (argc >= 5 && !app_parse_number_arg(argv[4], &length)) {
        app_puts("ERR: bad length\n");
        return;
    }
    if (!require_backend()) {
        return;
    }

    status = app_mem_bank_object_get(object_id, &object);
    if (status != MEMORY_BANK_OK) {
        app_puts("Object $");
        app_put_hex8(object_id);
        app_putc(' ');
        print_bank_status(status);
        app_putc('\n');
        return;
    }
    if (offset >= object.size) {
        app_puts("ERR: offset range\n");
        return;
    }
    if (length > (unsigned int)(object.size - offset)) {
        length = (unsigned int)(object.size - offset);
    }

    dump_object_bytes(object_id, offset, length);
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
    if (app_strcmp(argv[1], "pool") == 0) {
        pool_cmd(argc);
        return;
    }
    if (app_strcmp(argv[1], "alloc") == 0) {
        alloc_cmd(argc);
        return;
    }
    if (app_strcmp(argv[1], "free") == 0) {
        free_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "list") == 0) {
        list_cmd(argc);
        return;
    }
    if (app_strcmp(argv[1], "release") == 0) {
        release_cmd(argc, argv);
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
    if (app_strcmp(argv[1], "load") == 0) {
        load_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "dump") == 0) {
        dump_cmd(argc, argv);
        return;
    }
    if (app_strcmp(argv[1], "odump") == 0) {
        odump_cmd(argc, argv);
        return;
    }

    app_puts("ERR: unknown bank command\n");
}
