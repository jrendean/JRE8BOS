#include "os.h"
#include "commands.h"
#include "console.h"
#include "block_device.h"
#include "fat_read.h"
#include "platform.h"
#include "sys_util.h"

static unsigned char os_lcd_initialized;

static void os_exec_command(const char* command_line) {
    commands_execute(command_line);
}

static char os_console_getc(void) {
    return platform_console_getc();
}

static void os_dump_registers(void) {
    dump_registers();
}

static void os_lcd_ensure_initialized(void) {
    if (!os_lcd_initialized) {
        lcd_init();
        os_lcd_initialized = 1;
    }
}

static void os_lcd_clear(void) {
    os_lcd_ensure_initialized();
    lcd_clear();
}

static void os_lcd_putc(char c) {
    os_lcd_ensure_initialized();
    lcd_putc(c);
}

static void os_lcd_puts(const char* s) {
    os_lcd_ensure_initialized();
    lcd_printstring(s);
}

static void os_lcd_goto(unsigned char x, unsigned char y) {
    os_lcd_ensure_initialized();
    lcd_goto(x, y);
}

static block_device_status_t os_block_read(unsigned int lba, unsigned char* buffer) {
    return block_device_read(lba, buffer);
}

static unsigned char os_block_is_ready(void) {
    return block_device_is_ready();
}

static block_device_backend_t os_block_get_backend(void) {
    return block_device_get_backend();
}

static fat_status_t os_fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count) {
    return fat_list_files(entries, max_entries, count);
}

static fat_status_t os_fat_get_volume_label(char* label, unsigned int max_len) {
    return fat_get_volume_label(label, max_len);
}

static int os_get_args(char* buffer, char* argv[], int max_args) {
    sys_strcopy(buffer, transient_command_line, TRANSIENT_CMDLINE_MAX);
    return sys_tokenize(buffer, argv, max_args);
}

static void os_install_call_gate(void) {
    unsigned char* gate = (unsigned char*)OS_CALL_ADDR;
    unsigned int target = (unsigned int)os_machine_call_entry;

#if defined(_Z80)
    gate[0] = 0xC3;
#elif defined(_6502)
    gate[0] = 0x4C;
#else
    gate[0] = 0x00;
#endif
    gate[1] = (unsigned char)target;
    gate[2] = (unsigned char)(target >> 8);
}

void os_init(void) {
    transient_cache_t* cache = transient_cache;

    os_lcd_initialized = 0;
    os->abi_version = OS_ABI_VERSION;
    os->command_line = transient_command_line;
    os->exec = os_exec_command;
    os->console_getc = os_console_getc;
    os->console_putc = console_putc;
    os->console_puts = console_puts;
    os->console_getline = console_getline;
    os->console_put_hex8 = console_put_hex8;
    os->console_put_hex16 = console_put_hex16;
    os->dump_registers = os_dump_registers;
    os->block_set_backend = block_device_set_backend;
    os->block_init = block_device_init;
    os->block_read = os_block_read;
    os->block_is_ready = os_block_is_ready;
    os->block_get_backend = os_block_get_backend;
    os->fat_find_file = fat_find_file;
    os->fat_find_file_in_dir = fat_find_file_in_dir;
    os->fat_read_file_bytes = fat_read_file_bytes;
    os->fat_list_files = os_fat_list_files;
    os->fat_get_volume_label = os_fat_get_volume_label;
    os->strcmp = sys_strcmp;
    os->strchr = sys_strchr;
    os->strlen = sys_strlen;
    os->strncpy = sys_strncpy;
    os->strcopy = sys_strcopy;
    os->tokenize = sys_tokenize;
    os->parse_hex_byte = sys_parse_hex_byte;
    os->parse_hex_word = sys_parse_hex_word;
    os->parse_address_arg = sys_parse_address_arg;
    os->parse_hex_byte_arg = sys_parse_hex_byte_arg;
    os->parse_dec_u8_arg = sys_parse_dec_u8_arg;
    os->get_args = os_get_args;
    os->dump_memory_bytes = sys_dump_memory_bytes;
    os->lcd_clear = os_lcd_clear;
    os->lcd_putc = os_lcd_putc;
    os->lcd_puts = os_lcd_puts;
    os->lcd_goto = os_lcd_goto;
    os->vera_clear = vera_clear;
    os->vera_putc = vera_putc;
    os->vera_goto = vera_goto;
    os->led_count = platform_led_count;
    os->led_set = platform_led_set;
    os_install_call_gate();
    cache->valid = 0;
}
