#include "app_common.h"

static void mem_print_range(unsigned int start, unsigned int end) {
    app_putc('$');
    app_put_hex16(start);
    app_putc('-');
    app_putc('$');
    app_put_hex16(end);
}

static void mem_print_region_type(unsigned char type) {
    switch (type) {
        case OS_MEM_REGION_SYSTEM:
            app_puts("system");
            break;
        case OS_MEM_REGION_WORKSPACE:
            app_puts("work");
            break;
        case OS_MEM_REGION_TRANSIENT:
            app_puts("app");
            break;
        case OS_MEM_REGION_OS:
            app_puts("os");
            break;
        case OS_MEM_REGION_IO:
            app_puts("io");
            break;
        case OS_MEM_REGION_BANKED:
            app_puts("bank");
            break;
        case OS_MEM_REGION_RESERVED:
        default:
            app_puts("res");
            break;
    }
}

static void mem_print_summary(const os_memory_info_t* info) {
    memory_bank_info_t bank_info;

    app_puts("CPU ");
    app_puts(info->cpu);
    app_putc('\n');
    app_puts("Visible RAM ");
    app_put_dec16(info->visible_ram_kb);
    app_puts(" KiB\n");
    app_puts("ROM ");
    app_puts(info->rom_reclaimed ? "reclaimed\n" : "mapped\n");
    app_puts("Banked RAM ");
    app_puts(info->banked_supported ? "enabled\n" : "not enabled\n");
    app_mem_bank_get_info(&bank_info);
    app_puts("Bank window $");
    app_put_hex16(bank_info.window_base);
    app_putc('-');
    app_putc('$');
    app_put_hex16((unsigned int)(bank_info.window_base + bank_info.window_size - 1));
    app_putc('\n');
    app_puts("OS banks $");
    app_put_hex8(bank_info.os_first_bank);
    app_putc('-');
    app_putc('$');
    app_put_hex8((unsigned char)(bank_info.os_first_bank + bank_info.os_bank_count - 1));
    app_putc('\n');
    app_puts("App banks $");
    app_put_hex8(bank_info.app_first_bank);
    app_putc('-');
    app_putc('$');
    app_put_hex8((unsigned char)(bank_info.app_first_bank + bank_info.app_bank_count - 1));
    app_putc('\n');
}

static void mem_print_map(unsigned char region_count) {
    unsigned char i;
    os_memory_region_t region;

    for (i = 0; i < region_count; i++) {
        if (!app_mem_get_region(i, &region)) {
            break;
        }
        mem_print_range(region.start, region.end);
        app_putc(' ');
        mem_print_region_type(region.type);
        app_putc(' ');
        app_puts(region.name);
        app_putc('\n');
    }
}

static unsigned char mem_is_map_arg(const char* s) {
    return (unsigned char)((s[0] == 'm' || s[0] == 'M') &&
                           (s[1] == 'a' || s[1] == 'A') &&
                           (s[2] == 'p' || s[2] == 'P') &&
                           s[3] == '\0');
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    os_memory_info_t info;

    if (argc > 2) {
        app_puts("Usage: mem [map]\n");
        app_exit(1);
        return;
    }

    app_mem_get_info(&info);
    if (argc == 2) {
        if (!mem_is_map_arg(argv[1])) {
            app_puts("Usage: mem [map]\n");
            app_exit(1);
            return;
        }
        mem_print_map(info.region_count);
        app_exit_success();
        return;
    }

    mem_print_summary(&info);
    app_puts("Regions ");
    app_put_dec16(info.region_count);
    app_putc('\n');
    app_exit_success();
}
