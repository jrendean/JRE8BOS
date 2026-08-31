#include "memory_control.h"

extern fat_status_t os_file_read(unsigned char handle,
                                 unsigned char* buffer,
                                 unsigned int max_bytes,
                                 unsigned int* bytes_read);

/*
 * This is the system-side policy hook for reclaiming boot ROM address space.
 * Current supported systems always run from RAM and reclaim ROM during startup.
 */
#ifndef MEMORY_FULL_RAM_CONTROL_ADDR
#define MEMORY_FULL_RAM_CONTROL_ADDR 0x8003
#endif

#define MEMORY_FULL_RAM_CONTROL_VALUE 0x04

#define MEMORY_BANK_CONTROL_PORT 0x00
#define MEMORY_BANK_CONTROL_ROM_DISABLED 0x01
#define MEMORY_BANK_CONTROL_WINDOW_ENABLE 0x40

#if defined(_Z80)
#define MEMORY_BANK_HAS_BACKEND 1
#else
#define MEMORY_BANK_HAS_BACKEND 0
#endif

#if !defined(JRE8BOS_STAGE0) && MEMORY_BANK_HAS_BACKEND
#define MEMORY_BANK_ALLOC_BITMAP_BYTES ((MEMORY_BANK_TOTAL_BANKS + 7) / 8)

static unsigned char memory_bank_alloc_bitmap[MEMORY_BANK_ALLOC_BITMAP_BYTES];
static memory_bank_object_info_t memory_bank_objects[MEMORY_BANK_OBJECT_MAX];
#endif

#if MEMORY_BANK_HAS_BACKEND
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

static void memory_bank_write_control(unsigned char value) {
    unsigned int port_and_value = ((unsigned int)MEMORY_BANK_CONTROL_PORT << 8) | value;

    z80_io_write_asm(port_and_value);
}
#endif

static unsigned char memory_bank_is_supported(void) {
#if MEMORY_BANK_HAS_BACKEND
    return 1;
#else
    return 0;
#endif
}

#if MEMORY_BANK_HAS_BACKEND
static unsigned char memory_bank_control_value(unsigned char bank) {
    return (unsigned char)(MEMORY_BANK_CONTROL_ROM_DISABLED |
                           MEMORY_BANK_CONTROL_WINDOW_ENABLE |
                           (unsigned char)(bank << 1));
}

static unsigned char memory_bank_offset_ok(unsigned int offset) {
    return (unsigned char)(offset < MEMORY_BANK_WINDOW_SIZE);
}

static unsigned char memory_bank_buffer_outside_window(const unsigned char* buffer,
                                                        unsigned int length) {
    unsigned int address = (unsigned int)buffer;

    if (length == 0) {
        return 1;
    }
    if (address >= MEMORY_BANK_WINDOW_BASE &&
        address < MEMORY_BANK_WINDOW_BASE + MEMORY_BANK_WINDOW_SIZE) {
        return 0;
    }
    if (address < MEMORY_BANK_WINDOW_BASE &&
        length > (unsigned int)(MEMORY_BANK_WINDOW_BASE - address)) {
        return 0;
    }

    return 1;
}

static unsigned char memory_bank_is_app_bank(unsigned char bank) {
    return (unsigned char)(bank >= MEMORY_BANK_APP_FIRST_BANK &&
                           bank < (MEMORY_BANK_APP_FIRST_BANK + MEMORY_BANK_APP_BANK_COUNT));
}

static unsigned char memory_bank_validate_app_bank(unsigned char bank) {
    if (!memory_bank_is_supported()) {
        return MEMORY_BANK_UNSUPPORTED;
    }
    if (bank >= MEMORY_BANK_TOTAL_BANKS) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (!memory_bank_is_app_bank(bank)) {
        return MEMORY_BANK_RESERVED;
    }

    return MEMORY_BANK_OK;
}

static void memory_bank_select_raw(unsigned char bank) {
    memory_bank_write_control(memory_bank_control_value(bank));
}

static void memory_bank_os_workspace_init(void) {
    volatile unsigned char* p = (volatile unsigned char*)MEMORY_BANK_WINDOW_BASE;

    memory_bank_select_raw(MEMORY_BANK_OS_FIRST_BANK);
    p[0] = 'J';
    p[1] = 'R';
    p[2] = 'E';
    p[3] = '8';
    memory_bank_flat();
}

#endif

#if !defined(JRE8BOS_STAGE0) && MEMORY_BANK_HAS_BACKEND
static unsigned char memory_bank_bitmap_mask(unsigned char bank) {
    return (unsigned char)(1 << (bank & 0x07));
}

static unsigned char memory_bank_bitmap_get(unsigned char bank) {
    return (unsigned char)(memory_bank_alloc_bitmap[bank >> 3] & memory_bank_bitmap_mask(bank));
}

static void memory_bank_bitmap_set(unsigned char bank) {
    memory_bank_alloc_bitmap[bank >> 3] |= memory_bank_bitmap_mask(bank);
}

static void memory_bank_bitmap_clear(unsigned char bank) {
    memory_bank_alloc_bitmap[bank >> 3] &= (unsigned char)~memory_bank_bitmap_mask(bank);
}

static void memory_bank_copy_object_name(char* dst, const char* src) {
    unsigned char i = 0;

    if (src != 0) {
        while (i < MEMORY_BANK_OBJECT_NAME_LEN - 1 && src[i] != '\0') {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void memory_bank_object_clear(unsigned char index) {
    unsigned char i;

    memory_bank_objects[index].id = index;
    memory_bank_objects[index].used = 0;
    memory_bank_objects[index].name[0] = '\0';
    memory_bank_objects[index].size = 0;
    memory_bank_objects[index].bank_count = 0;
    for (i = 0; i < MEMORY_BANK_OBJECT_MAX_BANKS; i++) {
        memory_bank_objects[index].banks[i] = 0;
    }
}

static unsigned char memory_bank_object_owns_bank(unsigned char bank) {
    unsigned char object_index;

    for (object_index = 0; object_index < MEMORY_BANK_OBJECT_MAX; object_index++) {
        unsigned char bank_index;
        memory_bank_object_info_t* object = &memory_bank_objects[object_index];

        if (!object->used) {
            continue;
        }
        for (bank_index = 0; bank_index < object->bank_count; bank_index++) {
            if (object->banks[bank_index] == bank) {
                return 1;
            }
        }
    }

    return 0;
}
#endif

#if defined(_Z80) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#ifndef MEMORY_RECLAIM_PROBE_ADDR
#define MEMORY_RECLAIM_PROBE_ADDR 0x2000
#endif

static unsigned char memory_probe_low_ram(void) {
    volatile unsigned char* p = (volatile unsigned char*)MEMORY_RECLAIM_PROBE_ADDR;
    unsigned char old_value = *p;
    unsigned char ok;

    *p = 0xA5;
    ok = (unsigned char)(*p == 0xA5);
    *p = 0x5A;
    ok = (unsigned char)(ok && *p == 0x5A);
    *p = old_value;
    return ok;
}
#else
#define memory_probe_low_ram() 1
#endif

#if defined(_6502) && (defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_STAGE0))
#ifndef MEMORY_HIGH_BSS_ADDR
#define MEMORY_HIGH_BSS_ADDR 0xF000
#endif
#ifndef MEMORY_HIGH_BSS_SIZE
#define MEMORY_HIGH_BSS_SIZE 0x0E00
#endif

static void memory_clear_high_bss(void) {
    unsigned char* p = (unsigned char*)MEMORY_HIGH_BSS_ADDR;
    unsigned int size = MEMORY_HIGH_BSS_SIZE;

    while (size != 0) {
        *p++ = 0;
        size--;
    }
}
#else
#define memory_clear_high_bss() ((void)0)
#endif

unsigned char memory_can_reclaim_boot_rom(void) {
    return 1;
}

unsigned char memory_reclaim_boot_rom(void) {
#if defined(_Z80)
    memory_bank_write_control(MEMORY_BANK_CONTROL_ROM_DISABLED);
    if (!memory_probe_low_ram()) {
        return MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED;
    }
    return MEMORY_RECLAIM_BOOT_ROM_DONE;
#elif defined(_6502)
    *((volatile unsigned char*)MEMORY_FULL_RAM_CONTROL_ADDR) = MEMORY_FULL_RAM_CONTROL_VALUE;
    memory_clear_high_bss();
    return MEMORY_RECLAIM_BOOT_ROM_DONE;
#else
    return MEMORY_RECLAIM_BOOT_ROM_UNSUPPORTED;
#endif
}

void memory_bank_get_info(memory_bank_info_t* info) {
    if (info == 0) {
        return;
    }

    info->supported = memory_bank_is_supported();
    info->window_base = MEMORY_BANK_WINDOW_BASE;
    info->window_size = MEMORY_BANK_WINDOW_SIZE;
    info->total_banks = MEMORY_BANK_TOTAL_BANKS;
    info->first_safe_bank = MEMORY_BANK_FIRST_SAFE_BANK;
    info->os_first_bank = MEMORY_BANK_OS_FIRST_BANK;
    info->os_bank_count = MEMORY_BANK_OS_BANK_COUNT;
    info->app_first_bank = MEMORY_BANK_APP_FIRST_BANK;
    info->app_bank_count = MEMORY_BANK_APP_BANK_COUNT;
}

unsigned char memory_bank_select(unsigned char bank) {
#if MEMORY_BANK_HAS_BACKEND
    return memory_bank_validate_app_bank(bank);
#else
    (void)bank;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

void memory_bank_flat(void) {
#if MEMORY_BANK_HAS_BACKEND
    if (memory_bank_is_supported()) {
        memory_bank_write_control(MEMORY_BANK_CONTROL_ROM_DISABLED);
    }
#endif
}

unsigned char memory_bank_read_byte(unsigned char bank, unsigned int offset, unsigned char* value) {
#if defined(_Z80)
    volatile unsigned char* p;
    unsigned char read_value;
    unsigned char status;

    if (value == 0 || !memory_bank_offset_ok(offset)) {
        return MEMORY_BANK_BAD_RANGE;
    }

    status = memory_bank_validate_app_bank(bank);
    if (status != MEMORY_BANK_OK) {
        return status;
    }

    memory_bank_select_raw(bank);
    p = (volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    read_value = *p;
    memory_bank_flat();
    *value = read_value;
    return MEMORY_BANK_OK;
#else
    (void)bank;
    if (value == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    *value = 0;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

unsigned char memory_bank_write_byte(unsigned char bank, unsigned int offset, unsigned char value) {
#if defined(_Z80)
    volatile unsigned char* p;
    unsigned char status;

    if (!memory_bank_offset_ok(offset)) {
        return MEMORY_BANK_BAD_RANGE;
    }

    status = memory_bank_validate_app_bank(bank);
    if (status != MEMORY_BANK_OK) {
        return status;
    }

    memory_bank_select_raw(bank);
    p = (volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    *p = value;
    memory_bank_flat();
    return MEMORY_BANK_OK;
#else
    (void)bank;
    (void)value;
    if (offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

unsigned char memory_bank_read(unsigned char bank,
                               unsigned int offset,
                               unsigned char* buffer,
                               unsigned int length,
                               unsigned int* bytes_read) {
#if defined(_Z80)
    volatile unsigned char* p;
    unsigned int count = 0;
    unsigned char status;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (buffer == 0 || bytes_read == 0 || !memory_bank_offset_ok(offset) ||
        !memory_bank_buffer_outside_window(buffer, length)) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (length > (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset)) {
        length = (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset);
    }
    status = memory_bank_validate_app_bank(bank);
    if (status != MEMORY_BANK_OK) {
        return status;
    }
    if (length == 0) {
        return MEMORY_BANK_OK;
    }

    memory_bank_select_raw(bank);
    p = (volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
    while (count < length) {
        buffer[count] = p[count];
        count++;
    }
    memory_bank_flat();
    *bytes_read = count;
    return MEMORY_BANK_OK;
#else
    (void)bank;
    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (buffer == 0 || bytes_read == 0 || offset >= MEMORY_BANK_WINDOW_SIZE) {
        return MEMORY_BANK_BAD_RANGE;
    }
    (void)length;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

fat_status_t memory_bank_file_read(unsigned char bank,
                                   unsigned int offset,
                                   unsigned char handle,
                                   unsigned int max_bytes,
                                   unsigned int* bytes_read) {
#if defined(_Z80)
    fat_status_t status;
    unsigned char bank_status;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (bytes_read == 0 || !memory_bank_offset_ok(offset)) {
        return FAT_ERR_FORMAT;
    }
    if (max_bytes > (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset)) {
        max_bytes = (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset);
    }
    bank_status = memory_bank_validate_app_bank(bank);
    if (bank_status != MEMORY_BANK_OK) {
        return bank_status == MEMORY_BANK_UNSUPPORTED ? FAT_ERR_MEDIA : FAT_ERR_DENIED;
    }
    if (max_bytes == 0) {
        return FAT_OK;
    }

    memory_bank_select_raw(bank);
    status = os_file_read(handle,
                          (unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset),
                          max_bytes,
                          bytes_read);
    memory_bank_flat();
    return status;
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

void memory_bank_pool_reset(void) {
#if !defined(JRE8BOS_STAGE0) && MEMORY_BANK_HAS_BACKEND
    unsigned char i;

    memory_bank_os_workspace_init();
    for (i = 0; i < MEMORY_BANK_ALLOC_BITMAP_BYTES; i++) {
        memory_bank_alloc_bitmap[i] = 0;
    }
    for (i = 0; i < MEMORY_BANK_OBJECT_MAX; i++) {
        memory_bank_object_clear(i);
    }
#endif
}

unsigned char memory_bank_alloc(unsigned char* bank) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    if (bank != 0) {
        *bank = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#else
    unsigned char i;

    if (bank == 0) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (!memory_bank_is_supported()) {
        *bank = 0;
        return MEMORY_BANK_UNSUPPORTED;
    }

    for (i = 0; i < MEMORY_BANK_APP_BANK_COUNT; i++) {
        unsigned char candidate = (unsigned char)(MEMORY_BANK_APP_FIRST_BANK + i);

        if (!memory_bank_bitmap_get(candidate)) {
            memory_bank_bitmap_set(candidate);
            *bank = candidate;
            return MEMORY_BANK_OK;
        }
    }

    *bank = 0;
    return MEMORY_BANK_NO_FREE;
#endif
}

unsigned char memory_bank_free(unsigned char bank) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)bank;
    return MEMORY_BANK_UNSUPPORTED;
#else
    unsigned char status = memory_bank_validate_app_bank(bank);

    if (status != MEMORY_BANK_OK) {
        return status;
    }
    if (memory_bank_object_owns_bank(bank)) {
        return MEMORY_BANK_IN_USE;
    }

    memory_bank_bitmap_clear(bank);
    return MEMORY_BANK_OK;
#endif
}

unsigned char memory_bank_is_allocated(unsigned char bank, unsigned char* allocated) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)bank;
    if (allocated != 0) {
        *allocated = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#else
    unsigned char status;

    if (allocated == 0) {
        return MEMORY_BANK_BAD_RANGE;
    }

    status = memory_bank_validate_app_bank(bank);
    if (status != MEMORY_BANK_OK) {
        *allocated = 0;
        return status;
    }

    *allocated = (unsigned char)(memory_bank_bitmap_get(bank) != 0);
    return MEMORY_BANK_OK;
#endif
}

unsigned char memory_bank_object_register(const char* name,
                                          unsigned int size,
                                          const unsigned char* banks,
                                          unsigned char bank_count,
                                          unsigned char* object_id) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)name;
    (void)size;
    (void)banks;
    (void)bank_count;
    if (object_id != 0) {
        *object_id = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#else
    unsigned char i;
    unsigned char slot;

    if (object_id == 0 || bank_count > MEMORY_BANK_OBJECT_MAX_BANKS ||
        (bank_count != 0 && banks == 0)) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (!memory_bank_is_supported()) {
        *object_id = 0;
        return MEMORY_BANK_UNSUPPORTED;
    }
    for (i = 0; i < bank_count; i++) {
        unsigned char other;
        unsigned char status = memory_bank_validate_app_bank(banks[i]);

        if (status != MEMORY_BANK_OK) {
            *object_id = 0;
            return status;
        }
        if (!memory_bank_bitmap_get(banks[i])) {
            *object_id = 0;
            return MEMORY_BANK_NOT_FOUND;
        }
        if (memory_bank_object_owns_bank(banks[i])) {
            *object_id = 0;
            return MEMORY_BANK_IN_USE;
        }
        for (other = 0; other < i; other++) {
            if (banks[other] == banks[i]) {
                *object_id = 0;
                return MEMORY_BANK_BAD_RANGE;
            }
        }
    }

    for (slot = 0; slot < MEMORY_BANK_OBJECT_MAX; slot++) {
        if (!memory_bank_objects[slot].used) {
            memory_bank_objects[slot].used = 1;
            memory_bank_objects[slot].id = slot;
            memory_bank_copy_object_name(memory_bank_objects[slot].name, name);
            memory_bank_objects[slot].size = size;
            memory_bank_objects[slot].bank_count = bank_count;
            for (i = 0; i < MEMORY_BANK_OBJECT_MAX_BANKS; i++) {
                memory_bank_objects[slot].banks[i] =
                    (unsigned char)(i < bank_count ? banks[i] : 0);
            }
            *object_id = slot;
            return MEMORY_BANK_OK;
        }
    }

    *object_id = 0;
    return MEMORY_BANK_NO_FREE;
#endif
}

unsigned char memory_bank_object_get(unsigned char index, memory_bank_object_info_t* info) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)index;
    if (info != 0) {
        info->id = 0;
        info->used = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#else
    if (info == 0 || index >= MEMORY_BANK_OBJECT_MAX) {
        return MEMORY_BANK_BAD_RANGE;
    }

    *info = memory_bank_objects[index];
    if (!info->used) {
        return MEMORY_BANK_NOT_FOUND;
    }

    return MEMORY_BANK_OK;
#endif
}

unsigned char memory_bank_object_release(unsigned char object_id) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)object_id;
    return MEMORY_BANK_UNSUPPORTED;
#else
    unsigned char i;

    if (object_id >= MEMORY_BANK_OBJECT_MAX) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (!memory_bank_objects[object_id].used) {
        return MEMORY_BANK_NOT_FOUND;
    }

    for (i = 0; i < memory_bank_objects[object_id].bank_count; i++) {
        memory_bank_bitmap_clear(memory_bank_objects[object_id].banks[i]);
    }
    memory_bank_object_clear(object_id);
    return MEMORY_BANK_OK;
#endif
}

unsigned char memory_bank_object_read(unsigned char object_id,
                                      unsigned int offset,
                                      unsigned char* buffer,
                                      unsigned int length,
                                      unsigned int* bytes_read) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)object_id;
    (void)offset;
    (void)buffer;
    (void)length;
    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#else
    memory_bank_object_info_t* object;
    unsigned int count = 0;

    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    if (buffer == 0 || bytes_read == 0) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (object_id >= MEMORY_BANK_OBJECT_MAX) {
        return MEMORY_BANK_BAD_RANGE;
    }

    object = &memory_bank_objects[object_id];
    if (!object->used) {
        return MEMORY_BANK_NOT_FOUND;
    }
    if (offset > object->size) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (length > (unsigned int)(object->size - offset)) {
        length = (unsigned int)(object->size - offset);
    }

    while (count < length) {
        unsigned int current_offset = (unsigned int)(offset + count);
        unsigned char bank_index = (unsigned char)(current_offset >> 14);
        unsigned int bank_offset = (unsigned int)(current_offset & 0x3FFF);
        unsigned int chunk = (unsigned int)(MEMORY_BANK_WINDOW_SIZE - bank_offset);
        unsigned int chunk_read;
        unsigned char status;

        if (bank_index >= object->bank_count) {
            break;
        }
        if (chunk > (unsigned int)(length - count)) {
            chunk = (unsigned int)(length - count);
        }

        status = memory_bank_read(object->banks[bank_index],
                                  bank_offset,
                                  &buffer[count],
                                  chunk,
                                  &chunk_read);
        if (status != MEMORY_BANK_OK) {
            *bytes_read = count;
            return status;
        }
        if (chunk_read == 0) {
            break;
        }
        count = (unsigned int)(count + chunk_read);
    }

    *bytes_read = count;
    return MEMORY_BANK_OK;
#endif
}
