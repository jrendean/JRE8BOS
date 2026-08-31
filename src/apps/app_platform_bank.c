#include "app_common.h"
#include "app_platform_bank.h"

#define APP_BANK_CONTROL_PORT 0x00
#define APP_BANK_CONTROL_FLAT 0x01
#define APP_BANK_CONTROL_WINDOW 0x40

#if defined(_Z80)
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

static void app_platform_bank_write_control(unsigned char value) {
    unsigned int port_and_value = ((unsigned int)APP_BANK_CONTROL_PORT << 8) | value;

    z80_io_write_asm(port_and_value);
}

static unsigned char app_platform_bank_control_value(unsigned char bank) {
    return (unsigned char)(APP_BANK_CONTROL_FLAT |
                           APP_BANK_CONTROL_WINDOW |
                           (unsigned char)(bank << 1));
}
#endif

unsigned char app_platform_bank_select(unsigned char bank) {
#if defined(_Z80)
    if (bank >= MEMORY_BANK_TOTAL_BANKS) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (bank < MEMORY_BANK_APP_FIRST_BANK ||
        bank >= MEMORY_BANK_APP_FIRST_BANK + MEMORY_BANK_APP_BANK_COUNT) {
        return MEMORY_BANK_RESERVED;
    }
    return MEMORY_BANK_OK;
#else
    (void)bank;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

void app_platform_bank_flat(void) {
#if defined(_Z80)
    app_platform_bank_write_control(APP_BANK_CONTROL_FLAT);
#endif
}

unsigned char app_platform_bank_read_byte(unsigned char bank,
                                          unsigned int offset,
                                          unsigned char* value) {
#if defined(_Z80)
    unsigned char status = app_platform_bank_select(bank);

    if (value == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (status != MEMORY_BANK_OK) {
        return status;
    }

    app_platform_bank_write_control(app_platform_bank_control_value(bank));
    *value = *(volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    app_platform_bank_flat();
    return MEMORY_BANK_OK;
#else
    (void)bank;
    (void)offset;
    if (value != 0) {
        *value = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

unsigned char app_platform_bank_write_byte(unsigned char bank,
                                           unsigned int offset,
                                           unsigned char value) {
#if defined(_Z80)
    unsigned char status = app_platform_bank_select(bank);

    if (offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (status != MEMORY_BANK_OK) {
        return status;
    }

    app_platform_bank_write_control(app_platform_bank_control_value(bank));
    *(volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset) = value;
    app_platform_bank_flat();
    return MEMORY_BANK_OK;
#else
    (void)bank;
    (void)offset;
    (void)value;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

unsigned char app_platform_bank_read(unsigned char bank,
                                     unsigned int offset,
                                     unsigned char* buffer,
                                     unsigned int length,
                                     unsigned int* bytes_read) {
#if defined(_Z80)
    unsigned char status = app_platform_bank_select(bank);
    unsigned int count;
    volatile unsigned char* source;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (buffer == 0 || bytes_read == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (status != MEMORY_BANK_OK) {
        return status;
    }
    if (length > (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset)) {
        length = (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset);
    }

    app_platform_bank_write_control(app_platform_bank_control_value(bank));
    source = (volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    for (count = 0; count < length; count++) {
        buffer[count] = source[count];
    }
    app_platform_bank_flat();
    *bytes_read = count;
    return MEMORY_BANK_OK;
#else
    (void)bank;
    (void)offset;
    (void)buffer;
    (void)length;
    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

fat_status_t app_platform_bank_file_read(unsigned char bank,
                                         unsigned int offset,
                                         unsigned char handle,
                                         unsigned int max_bytes,
                                         unsigned int* bytes_read) {
#if defined(_Z80)
    unsigned char status = app_platform_bank_select(bank);
    fat_status_t result;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (bytes_read == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return FAT_ERR_FORMAT;
    }
    if (status != MEMORY_BANK_OK) {
        return status == MEMORY_BANK_UNSUPPORTED ? FAT_ERR_MEDIA : FAT_ERR_DENIED;
    }
    if (max_bytes > (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset)) {
        max_bytes = (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset);
    }

    app_platform_bank_write_control(app_platform_bank_control_value(bank));
    result = app_file_read(handle,
                           (unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset),
                           max_bytes,
                           bytes_read);
    app_platform_bank_flat();
    return result;
#else
    (void)bank;
    (void)offset;
    (void)handle;
    (void)max_bytes;
    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    return FAT_ERR_MEDIA;
#endif
}
