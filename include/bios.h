#ifndef BIOS_H
#define BIOS_H

#include "block_device.h"
#include "fat_read.h"
#include "platform.h"

typedef struct {
    unsigned int abi_version;
    void (*console_init)(void);
    char (*console_getc)(void);
    void (*console_putc)(char c);
    void (*lcd_init)(void);
    void (*lcd_putc)(char c);
    void (*lcd_clear)(void);
    void (*lcd_goto)(unsigned char x, unsigned char y);
    void (*lcd_puts)(const char* s);
    void (*vera_init)(void);
    void (*vera_putc)(char c);
    void (*vera_clear)(void);
    void (*vera_set_color)(unsigned char color);
    void (*vera_set_border)(unsigned char color);
    void (*vera_goto)(unsigned char x, unsigned char y);
    void (*vera_puts)(const char* s);
    void (*vera_write_reg)(unsigned char reg, unsigned char value);
    unsigned char (*vera_read_reg)(unsigned char reg);
    void (*led_init)(void);
    unsigned char (*led_count)(void);
    void (*led_set)(unsigned char led, unsigned char on);
    void (*spi_init)(void);
    unsigned char (*spi_transfer)(unsigned char tx_byte);
    void (*spi_set_cs)(unsigned char level);
    unsigned char (*spi_select_bus)(unsigned char bus);
    unsigned char (*spi_get_bus)(void);
    unsigned char (*spi_has_card_detect)(void);
    unsigned char (*spi_has_write_protect)(void);
    unsigned char (*spi_card_detect)(void);
    unsigned char (*spi_write_protect)(void);
    unsigned char (*spi_raw_inputs)(void);
    void (*run_program)(unsigned int address);
    void (*dump_registers)(void);
    unsigned char (*block_set_backend)(block_device_backend_t backend);
    block_device_status_t (*block_init)(void);
    block_device_status_t (*block_read)(unsigned int lba, unsigned char* buffer);
    unsigned char (*block_is_ready)(void);
    block_device_backend_t (*block_get_backend)(void);
    fat_status_t (*fat_init)(void);
    fat_status_t (*fat_find_file)(const char* filename, fat_dirent_t* entry);
    fat_status_t (*fat_read_file)(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int* bytes_read);
    fat_status_t (*fat_read_file_bytes)(fat_dirent_t* entry, unsigned int offset, unsigned char* buffer, unsigned int max_bytes, unsigned int* bytes_read);
    fat_status_t (*fat_list_files)(fat_dirent_t* entries, unsigned int max_entries, unsigned int* count);
    fat_status_t (*fat_get_volume_label)(char* label, unsigned int max_len);
    fat_status_t (*fat_find_file_in_dir)(const char* dirname, const char* filename, fat_dirent_t* entry);
} bios_vector_table_t;

#define BIOS_ABI_VERSION 0x0002

extern const bios_vector_table_t bios;

#if defined(SYSTEM_IMAGE)
#ifndef SYSTEM_BIOS_ADDR
#define SYSTEM_BIOS_ADDR 0x0000
#endif

#define system_bios ((const bios_vector_table_t*)SYSTEM_BIOS_ADDR)
#define bios_console_init       system_bios->console_init
#define bios_console_getc       system_bios->console_getc
#define bios_console_putc       system_bios->console_putc
#define bios_lcd_init           system_bios->lcd_init
#define bios_lcd_putc           system_bios->lcd_putc
#define bios_lcd_clear          system_bios->lcd_clear
#define bios_lcd_goto           system_bios->lcd_goto
#define bios_lcd_puts           system_bios->lcd_puts
#define bios_vera_init          system_bios->vera_init
#define bios_vera_putc          system_bios->vera_putc
#define bios_vera_clear         system_bios->vera_clear
#define bios_vera_set_color     system_bios->vera_set_color
#define bios_vera_set_border    system_bios->vera_set_border
#define bios_vera_goto          system_bios->vera_goto
#define bios_vera_puts          system_bios->vera_puts
#define bios_vera_write_reg     system_bios->vera_write_reg
#define bios_vera_read_reg      system_bios->vera_read_reg
#define bios_led_init           system_bios->led_init
#define bios_led_count          system_bios->led_count
#define bios_led_set            system_bios->led_set
#define bios_spi_init           system_bios->spi_init
#define bios_spi_transfer       system_bios->spi_transfer
#define bios_spi_set_cs         system_bios->spi_set_cs
#define bios_spi_select_bus     system_bios->spi_select_bus
#define bios_spi_get_bus        system_bios->spi_get_bus
#define bios_spi_has_card_detect system_bios->spi_has_card_detect
#define bios_spi_has_write_protect system_bios->spi_has_write_protect
#define bios_spi_card_detect    system_bios->spi_card_detect
#define bios_spi_write_protect  system_bios->spi_write_protect
#define bios_spi_raw_inputs     system_bios->spi_raw_inputs
#define bios_run_program        system_bios->run_program
#define bios_dump_registers     system_bios->dump_registers
#define bios_block_set_backend  system_bios->block_set_backend
#define bios_block_init         system_bios->block_init
#define bios_block_read         system_bios->block_read
#define bios_block_is_ready     system_bios->block_is_ready
#define bios_block_get_backend  system_bios->block_get_backend
#define bios_fat_init           system_bios->fat_init
#define bios_fat_find_file      system_bios->fat_find_file
#define bios_fat_read_file      system_bios->fat_read_file
#define bios_fat_read_file_bytes system_bios->fat_read_file_bytes
#define bios_fat_list_files     system_bios->fat_list_files
#define bios_fat_get_volume_label system_bios->fat_get_volume_label
#define bios_fat_find_file_in_dir system_bios->fat_find_file_in_dir
#else
#define bios_console_init       platform_console_init
#define bios_console_getc       platform_console_getc
#define bios_console_putc       platform_console_putc
#define bios_lcd_init           lcd_init
#define bios_lcd_putc           lcd_putc
#define bios_lcd_clear          lcd_clear
#define bios_lcd_goto           lcd_goto
#define bios_lcd_puts           lcd_printstring
#define bios_vera_init          vera_init
#define bios_vera_putc          vera_putc
#define bios_vera_clear         vera_clear
#define bios_vera_set_color     vera_setcolor
#define bios_vera_set_border    vera_setborder
#define bios_vera_goto          vera_goto
#define bios_vera_puts          vera_printstring
#define bios_vera_write_reg     platform_vera_write_reg
#define bios_vera_read_reg      platform_vera_read_reg
#define bios_led_init           platform_led_init
#define bios_led_count          platform_led_count
#define bios_led_set            platform_led_set
#define bios_spi_init           platform_spi_init
#define bios_spi_transfer       platform_spi_transfer
#define bios_spi_set_cs         platform_spi_set_cs
#define bios_spi_select_bus     platform_spi_select_bus
#define bios_spi_get_bus        platform_spi_get_bus
#define bios_spi_has_card_detect platform_spi_has_card_detect
#define bios_spi_has_write_protect platform_spi_has_write_protect
#define bios_spi_card_detect    platform_spi_card_detect
#define bios_spi_write_protect  platform_spi_write_protect
#define bios_spi_raw_inputs     platform_spi_raw_inputs
#define bios_run_program        system_run_program
#define bios_dump_registers     dump_registers
#define bios_block_set_backend  block_device_set_backend
#define bios_block_init         block_device_init
#define bios_block_read         block_device_read
#define bios_block_is_ready     block_device_is_ready
#define bios_block_get_backend  block_device_get_backend
#define bios_fat_init           fat_init
#define bios_fat_find_file      fat_find_file
#define bios_fat_read_file      fat_read_file
#define bios_fat_read_file_bytes fat_read_file_bytes
#define bios_fat_list_files     fat_list_files
#define bios_fat_get_volume_label fat_get_volume_label
#define bios_fat_find_file_in_dir fat_find_file_in_dir
#endif

#endif
