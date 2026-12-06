#include "app_common.h"
#include "app_platform_bank.h"

#define APP_BANK_CONTROL_PORT 0x00
#define APP_BANK_CONTROL_FLAT 0x01
#define APP_BANK_CONTROL_WINDOW 0x40

#if defined(_Z80)
/*
 * Z80 bank control uses the shared port-I/O primitive in
 * platform/z80/common/io_z80.asm. The mapped window is safe to access from C,
 * so this platform does not need an app_platform_bank_z80.asm shim.
 */
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;
#elif defined(_6502)
#ifndef MEMORY_FULL_RAM_CONTROL_ADDR
#define MEMORY_FULL_RAM_CONTROL_ADDR 0xFE00
#endif

#pragma data-name(push, "BANKDATA")
unsigned int app_platform_bank_6502_address = 0;
unsigned char app_platform_bank_6502_control = 0;
unsigned char app_platform_bank_6502_value = 0;
#pragma data-name(pop)

void app_platform_bank_6502_read_asm(void);
void app_platform_bank_6502_write_asm(void);
#endif

static void app_platform_bank_write_control(unsigned char value) {
#if defined(_Z80)
    unsigned int port_and_value = ((unsigned int)APP_BANK_CONTROL_PORT << 8) | value;

    z80_io_write_asm(port_and_value);
#else
    *((volatile unsigned char*)MEMORY_FULL_RAM_CONTROL_ADDR) = value;
#endif
}

static unsigned char app_platform_bank_control_value(unsigned char bank) {
    return (unsigned char)(APP_BANK_CONTROL_FLAT |
                           APP_BANK_CONTROL_WINDOW |
                           (unsigned char)(bank << 1));
}

unsigned char app_platform_bank_select(unsigned char bank) {
#if defined(_Z80) || defined(_6502)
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
#if defined(_Z80) || defined(_6502)
    app_platform_bank_write_control(APP_BANK_CONTROL_FLAT);
#endif
}

unsigned char app_platform_bank_read_byte(unsigned char bank,
                                          unsigned int offset,
                                          unsigned char* value) {
#if defined(_Z80)
    unsigned char status = app_platform_bank_select(bank);
    unsigned char sample;

    if (value == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (status != MEMORY_BANK_OK) {
        return status;
    }

    app_platform_bank_write_control(app_platform_bank_control_value(bank));
    sample = *(volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    app_platform_bank_flat();
    /* A caller's output may be ordinary BSS at $7800. Publish only after
     * restoring flat RAM, otherwise its backup lands in the selected bank. */
    *value = sample;
    return MEMORY_BANK_OK;
#elif defined(_6502)
    unsigned char status = app_platform_bank_select(bank);
    if (value == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (status != MEMORY_BANK_OK) {
        return status;
    }
    app_platform_bank_6502_address = (unsigned int)(MEMORY_BANK_WINDOW_BASE + offset);
    app_platform_bank_6502_control = app_platform_bank_control_value(bank);
    app_platform_bank_6502_read_asm();
    *value = app_platform_bank_6502_value;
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
#elif defined(_6502)
    unsigned char status = app_platform_bank_select(bank);
    if (offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (status != MEMORY_BANK_OK) {
        return status;
    }
    app_platform_bank_6502_address = (unsigned int)(MEMORY_BANK_WINDOW_BASE + offset);
    app_platform_bank_6502_control = app_platform_bank_control_value(bank);
    app_platform_bank_6502_value = value;
    app_platform_bank_6502_write_asm();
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
#if defined(_Z80) || defined(_6502)
    unsigned char status = app_platform_bank_select(bank);
    unsigned int count;
#if defined(_Z80)
    volatile unsigned char* source;
#endif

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

#if defined(_Z80)
    if (length && (unsigned int)buffer < 0x8000U &&
        ((unsigned int)buffer >= MEMORY_BANK_WINDOW_BASE ||
         length > MEMORY_BANK_WINDOW_BASE - (unsigned int)buffer))
        return MEMORY_BANK_BAD_RANGE;
    app_platform_bank_write_control(app_platform_bank_control_value(bank));
    source = (volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    for (count = 0; count < length; count++) {
        buffer[count] = source[count];
    }
    app_platform_bank_flat();
#else
    for (count = 0; count < length; count++) {
        status = app_platform_bank_read_byte(bank, (unsigned int)(offset + count), &buffer[count]);
        if (status != MEMORY_BANK_OK) {
            return status;
        }
    }
#endif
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
    return app_mem_bank_file_read(bank, offset, handle, max_bytes, bytes_read);
}
