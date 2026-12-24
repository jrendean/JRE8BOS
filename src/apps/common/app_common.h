#ifndef APP_COMMON_H
#define APP_COMMON_H

#include "bdos.h"
#include "os.h"
#include "transient.h"

#define APP_INPUT_BUFFER TRANSIENT_CMDLINE_MAX
#define APP_MAX_ARGS 16
#define APP_HEX_LINE_BUFFER 64

#define app_putc bdos_console_putc
#define app_puts bdos_console_puts
#define app_get_version bdos_get_version
#define app_get_command_line bdos_get_command_line
#define app_exit bdos_exit
#define app_exit_success bdos_exit_success
#define app_put_hex8 os->console_put_hex8
#define app_put_hex16 os->console_put_hex16
#define app_put_dec16 os->console_put_dec16
#define app_getline os->console_getline
#define app_strchr os->strchr
#define app_strlen os->strlen
#define app_strcopy os->strcopy
#define app_has_wildcard os->has_wildcard
#define app_wildcard_match os->wildcard_match
#define app_path_resolve os->path_resolve
#define app_path_has_separator os->path_has_separator
#define app_parse_hex_byte os->parse_hex_byte
#define app_parse_hex_word os->parse_hex_word
#define app_parse_address_arg os->parse_address_arg
#define app_parse_hex_byte_arg os->parse_hex_byte_arg
#define app_parse_dec_u8_arg os->parse_dec_u8_arg
#define app_parse_number_arg os->parse_number_arg
#define app_parse_number_u8_arg os->parse_number_u8_arg
#define app_get_args os->get_args
#define app_file_open_read os->file_open_read
#define app_file_read os->file_read
#define app_file_close os->file_close
#define app_dir_open os->dir_open
#define app_dir_read os->dir_read
#define app_dir_close os->dir_close
#define app_mem_get_info os->mem_get_info
#define app_mem_get_region os->mem_get_region
#define app_mem_bank_get_info os->mem_bank_get_info
#define app_mem_bank_alloc os->mem_bank_alloc
#define app_mem_bank_free os->mem_bank_free
#define app_mem_bank_is_allocated os->mem_bank_is_allocated
#define app_mem_bank_object_register os->mem_bank_object_register
#define app_mem_bank_object_get os->mem_bank_object_get
#define app_mem_bank_object_release os->mem_bank_object_release
#define app_mem_bank_object_read os->mem_bank_object_read
#define app_mem_bank_object_write os->mem_bank_object_write
#define app_mem_bank_object_truncate os->mem_bank_object_truncate
#define app_mem_bank_file_read os->mem_bank_file_read
#define app_fat_invalidate_media_cache os->fat_invalidate_media_cache
#define app_input_poll os->input_poll
#define app_vera_clear os->vera_clear
#define app_vera_putc os->vera_putc
#define app_vera_goto os->vera_goto
#define app_getcwd os->getcwd

/* Utility command keywords follow the shell's case-insensitive convention. */
#if defined(APP_USES_COMMAND_KEYWORDS)
static int app_strcmp(const char* a, const char* b) {
    unsigned char ca;
    unsigned char cb;

    do {
        ca = (unsigned char)*a++;
        cb = (unsigned char)*b++;
        if (ca >= 'a' && ca <= 'z') {
            ca = (unsigned char)(ca - ('a' - 'A'));
        }
        if (cb >= 'a' && cb <= 'z') {
            cb = (unsigned char)(cb - ('a' - 'A'));
        }
        if (ca != cb) {
            return (int)ca - (int)cb;
        }
    } while (ca != '\0');

    return 0;
}
#endif

void app_dump_memory_bytes(const unsigned char* data, unsigned int address, unsigned int length);
void app_run_program(unsigned int address);
void app_platform_dump_registers(void);

#endif
