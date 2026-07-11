#include "os.h"
#include "bios.h"
#include "commands.h"
#include "console.h"
#include "block_device.h"
#include "fat_read.h"
#include "sys_util.h"

static void os_exec_command(const char* command_line) {
    commands_execute(command_line);
}

static char os_console_getc(void) {
    return bios_console_getc();
}

static void os_dump_registers(void) {
    bios_dump_registers();
}

static block_device_status_t os_block_read(unsigned int lba, unsigned char* buffer) {
    return bios_block_read(lba, buffer);
}

static unsigned char os_block_is_ready(void) {
    return bios_block_is_ready();
}

static block_device_backend_t os_block_get_backend(void) {
    return bios_block_get_backend();
}

static fat_status_t os_fat_list_files(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count) {
    return bios_fat_list_files(entries, max_entries, count);
}

static fat_status_t os_fat_get_volume_label(char* label, unsigned int max_len) {
    return bios_fat_get_volume_label(label, max_len);
}

static int os_get_args(char* buffer, char* argv[], int max_args) {
    sys_strcopy(buffer, transient_command_line, TRANSIENT_CMDLINE_MAX);
    return sys_tokenize(buffer, argv, max_args);
}

static const os_vector_table_t os_services = {
    OS_ABI_VERSION,
    transient_command_line,
    os_exec_command,
    os_console_getc,
    console_putc,
    console_puts,
    console_getline,
    console_put_hex8,
    console_put_hex16,
    os_dump_registers,
    block_device_set_backend,
    block_device_init,
    os_block_read,
    os_block_is_ready,
    os_block_get_backend,
    fat_find_file,
    fat_find_file_in_dir,
    fat_read_file_bytes,
    os_fat_list_files,
    os_fat_get_volume_label,
    sys_strcmp,
    sys_strchr,
    sys_strlen,
    sys_strncpy,
    sys_strcopy,
    sys_tokenize,
    sys_parse_hex_byte,
    sys_parse_hex_word,
    sys_parse_address_arg,
    sys_parse_hex_byte_arg,
    sys_parse_dec_u8_arg,
    os_get_args,
    sys_dump_memory_bytes
};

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

    *os = os_services;
    os_install_call_gate();
    cache->valid = 0;
}
