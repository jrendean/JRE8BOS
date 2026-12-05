#include "memory_control.h"
#include <string.h>
#if defined(_Z80) && defined(JRE8BOS_SYSTEM)
void memory_bank_copy_z80(void* destination,const void* source,unsigned int count) __z88dk_callee;
#define memory_bank_copy memory_bank_copy_z80
#else
#define memory_bank_copy memcpy
#endif

/*
 * This is the system-side policy hook for reclaiming boot ROM address space.
 * Current supported systems always run from RAM and reclaim ROM during startup.
 */
#ifndef MEMORY_FULL_RAM_CONTROL_ADDR
#define MEMORY_FULL_RAM_CONTROL_ADDR 0xFE00
#endif

#define MEMORY_FULL_RAM_CONTROL_VALUE 0x01

#define MEMORY_BANK_CONTROL_PORT 0x00
#define MEMORY_BANK_CONTROL_ROM_DISABLED 0x01
#define MEMORY_BANK_CONTROL_WINDOW_ENABLE 0x40

#if defined(_Z80) || defined(_6502)
#define MEMORY_BANK_HAS_BACKEND 1
#else
#define MEMORY_BANK_HAS_BACKEND 0
#endif

#if !defined(JRE8BOS_STAGE0) && MEMORY_BANK_HAS_BACKEND
#define MEMORY_BANK_ALLOC_BITMAP_BYTES ((MEMORY_BANK_TOTAL_BANKS + 7) / 8)

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif
static unsigned char memory_bank_alloc_bitmap[MEMORY_BANK_ALLOC_BITMAP_BYTES];
static unsigned char memory_bank_object_bitmap[MEMORY_BANK_ALLOC_BITMAP_BYTES];
static memory_bank_object_info_t memory_bank_objects[MEMORY_BANK_OBJECT_MAX];
#if defined(_6502)
/* Kept small because the resident 6502 workspace below $2C00 is limited. */
unsigned char memory_bank_6502_buffer[16];
typedef char memory_bank_6502_chunk_fits[(sizeof(memory_bank_6502_buffer)<256)?1:-1];
unsigned int memory_bank_6502_address;
unsigned char memory_bank_6502_control;
unsigned char memory_bank_6502_count;
#endif
#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

#if defined(_6502) && MEMORY_BANK_HAS_BACKEND
void __fastcall__ memory_bank_6502_read_asm(unsigned char* destination);
void memory_bank_6502_write_asm(void);
#endif
#endif

#if MEMORY_BANK_HAS_BACKEND
#if defined(_Z80)
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;
#endif

static void memory_bank_write_control(unsigned char value) {
#if defined(_Z80)
    unsigned int port_and_value = ((unsigned int)MEMORY_BANK_CONTROL_PORT << 8) | value;

    z80_io_write_asm(port_and_value);
#else
    *((volatile unsigned char*)MEMORY_FULL_RAM_CONTROL_ADDR) = value;
#endif
}
#endif

#if MEMORY_BANK_HAS_BACKEND
static unsigned char memory_bank_control_value(unsigned char bank) {
    return (unsigned char)(MEMORY_BANK_CONTROL_ROM_DISABLED |
                           MEMORY_BANK_CONTROL_WINDOW_ENABLE |
                           (unsigned char)(bank << 1));
}

static unsigned char memory_bank_buffer_outside_window(const unsigned char* buffer,
                                                        unsigned int length) {
    unsigned int address = (unsigned int)buffer;

    if (length == 0) {
        return 1;
    }
    if((unsigned int)(length-1)>(unsigned int)(0xFFFFU-address)) return 0;
    if (address >= MEMORY_BANK_WINDOW_BASE && address < 0x8000U) {
        return 0;
    }
    if (address < MEMORY_BANK_WINDOW_BASE &&
        length > (unsigned int)(MEMORY_BANK_WINDOW_BASE - address)) {
        return 0;
    }

    return 1;
}

static unsigned char memory_bank_validate_app_bank(unsigned char bank) {
    if (bank >= MEMORY_BANK_TOTAL_BANKS) {
        return MEMORY_BANK_BAD_RANGE;
    }
    if (bank < MEMORY_BANK_APP_FIRST_BANK ||
        bank >= (MEMORY_BANK_APP_FIRST_BANK + MEMORY_BANK_APP_BANK_COUNT)) {
        return MEMORY_BANK_RESERVED;
    }

    return MEMORY_BANK_OK;
}

static void memory_bank_select_raw(unsigned char bank) {
    memory_bank_write_control(memory_bank_control_value(bank));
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

static unsigned char memory_bank_object_owns_bank(unsigned char bank) {
    return (unsigned char)(memory_bank_object_bitmap[bank >> 3] & memory_bank_bitmap_mask(bank));
}

static void memory_bank_object_claim_bank(unsigned char bank) {
    memory_bank_object_bitmap[bank >> 3] |= memory_bank_bitmap_mask(bank);
}

static void memory_bank_object_release_bank(unsigned char bank) {
    memory_bank_object_bitmap[bank >> 3] &= (unsigned char)~memory_bank_bitmap_mask(bank);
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
    memset(&memory_bank_objects[index],0,sizeof memory_bank_objects[index]);
    memory_bank_objects[index].id = index;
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

    info->supported = MEMORY_BANK_HAS_BACKEND ? 1 : 0;
    info->window_base = MEMORY_BANK_WINDOW_BASE;
    info->window_size = MEMORY_BANK_WINDOW_SIZE;
    info->total_banks = MEMORY_BANK_TOTAL_BANKS;
    info->first_safe_bank = MEMORY_BANK_FIRST_SAFE_BANK;
    info->os_first_bank = MEMORY_BANK_OS_FIRST_BANK;
    info->os_bank_count = MEMORY_BANK_OS_BANK_COUNT;
    info->app_first_bank = MEMORY_BANK_APP_FIRST_BANK;
    info->app_bank_count = MEMORY_BANK_APP_BANK_COUNT;
}

void memory_bank_flat(void) {
#if MEMORY_BANK_HAS_BACKEND
    memory_bank_write_control(MEMORY_BANK_CONTROL_ROM_DISABLED);
#endif
}

unsigned char memory_bank_select_app(unsigned char bank) {
#if MEMORY_BANK_HAS_BACKEND
    unsigned char status = memory_bank_validate_app_bank(bank);

    if (status != MEMORY_BANK_OK) {
        return status;
    }
    memory_bank_select_raw(bank);
    return MEMORY_BANK_OK;
#else
    (void)bank;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

#if defined(_Z80)
void memory_bank_os_workspace_map(void) {
#if MEMORY_BANK_HAS_BACKEND
    memory_bank_select_raw(MEMORY_BANK_OS_FIRST_BANK);
#endif
}

#endif

#if MEMORY_BANK_HAS_BACKEND
/* Object transfer is the sole caller. It already validates the object, bank
 * index, nonnull pointers and EOF, and bounds this positive chunk to one bank.
 * Registered object banks are validated at registration and remain OS-owned.
 * Keep Z80's per-chunk flat-destination check; 6502 retains its bounce fallback. */
static unsigned char memory_bank_read_chunk(unsigned char bank,
                                           unsigned int offset,
                                           unsigned char* buffer,
                                           unsigned int length,
                                           unsigned int* bytes_read) {
    unsigned int count;
#if defined(_Z80)
    if(!memory_bank_buffer_outside_window(buffer,length)) {
        *bytes_read=0;return MEMORY_BANK_BAD_RANGE;
    }
#endif
#if defined(_6502)
    /* Control is constant for this bank. Advance pointers and the remaining
     * length; a chunk is at most 16 bytes, so its local needs only one byte. */
    memory_bank_6502_address = (unsigned int)(MEMORY_BANK_WINDOW_BASE + offset);
    memory_bank_6502_control = memory_bank_control_value(bank);
    count = length;
    /* The resident loop can write directly below the mapped window. A zero
     * byte count represents 256, never an empty read (handled above). Other
     * destinations retain the small bounce buffer and existing mapping rules. */
    if((unsigned int)buffer<0x4000 && length<=256 &&
       length<=0x4000-(unsigned int)buffer) {
        memory_bank_6502_count=(unsigned char)length;
        memory_bank_6502_read_asm(buffer);
    } else {
      while (length) {
        unsigned char chunk = sizeof(memory_bank_6502_buffer);

        if (length < sizeof(memory_bank_6502_buffer)) chunk = (unsigned char)length;
        memory_bank_6502_count = (unsigned char)chunk;
        memory_bank_6502_read_asm(memory_bank_6502_buffer);
        memcpy(buffer,memory_bank_6502_buffer,chunk);
        buffer += chunk;
        length = (unsigned int)(length - chunk);
        memory_bank_6502_address = (unsigned int)(memory_bank_6502_address + chunk);
      }
    }
#else
    {
        volatile unsigned char* p;
        memory_bank_select_raw(bank);
        p = (volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE + offset);
        memory_bank_copy(buffer,(const void*)p,length);
        count=length;
        memory_bank_flat();
    }
#endif
    *bytes_read = count;
    return MEMORY_BANK_OK;
}
#endif

unsigned char memory_bank_write_raw(unsigned char bank,
                                    unsigned int offset,
                                    const unsigned char* buffer,
                                    unsigned int length) {
#if defined(_6502) && MEMORY_BANK_HAS_BACKEND
    unsigned char status;

    if (buffer == 0 || offset >= MEMORY_BANK_WINDOW_SIZE ||
        length > (unsigned int)(MEMORY_BANK_WINDOW_SIZE - offset)) {
        return MEMORY_BANK_BAD_RANGE;
    }
    status = memory_bank_validate_app_bank(bank);
    if (status != MEMORY_BANK_OK) {
        return status;
    }
    memory_bank_6502_address = (unsigned int)(MEMORY_BANK_WINDOW_BASE + offset);
    memory_bank_6502_control = memory_bank_control_value(bank);
    while (length) {
        unsigned char chunk = sizeof(memory_bank_6502_buffer);

        if (length < sizeof(memory_bank_6502_buffer)) chunk = (unsigned char)length;
        memcpy(memory_bank_6502_buffer,buffer,chunk);
        memory_bank_6502_count = (unsigned char)chunk;
        memory_bank_6502_write_asm();
        buffer += chunk;
        length = (unsigned int)(length - chunk);
        memory_bank_6502_address = (unsigned int)(memory_bank_6502_address + chunk);
    }
    return MEMORY_BANK_OK;
#elif defined(_Z80) && MEMORY_BANK_HAS_BACKEND
    unsigned char status;
    volatile unsigned char* target;
    if(buffer==0 || offset>=MEMORY_BANK_WINDOW_SIZE ||
       length>MEMORY_BANK_WINDOW_SIZE-offset || !memory_bank_buffer_outside_window(buffer,length))
        return MEMORY_BANK_BAD_RANGE;
    status=memory_bank_validate_app_bank(bank);
    if(status!=MEMORY_BANK_OK) return status;
    if(length) {
        memory_bank_select_raw(bank);
        target=(volatile unsigned char*)(MEMORY_BANK_WINDOW_BASE+offset);
        memory_bank_copy((void*)target,buffer,length);
        memory_bank_flat();
    }
    return MEMORY_BANK_OK;
#else
    (void)bank;
    (void)offset;
    (void)buffer;
    (void)length;
    return MEMORY_BANK_UNSUPPORTED;
#endif
}

void memory_bank_pool_reset(void) {
#if !defined(JRE8BOS_STAGE0) && MEMORY_BANK_HAS_BACKEND
    unsigned char i;

    for (i = 0; i < MEMORY_BANK_ALLOC_BITMAP_BYTES; i++) {
        memory_bank_alloc_bitmap[i] = 0;
        memory_bank_object_bitmap[i] = 0;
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
            for (i = 0; i < bank_count; i++) {
                memory_bank_object_claim_bank(banks[i]);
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
    unsigned char status=memory_bank_object_truncate(object_id,0);
    if(status!=MEMORY_BANK_OK) return status;
    memory_bank_object_clear(object_id);
    return MEMORY_BANK_OK;
#endif
}

unsigned char memory_bank_object_truncate(unsigned char object_id,unsigned int size) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)object_id;(void)size;return MEMORY_BANK_UNSUPPORTED;
#else
    memory_bank_object_info_t* object;unsigned char needed,bank;
    if(object_id>=MEMORY_BANK_OBJECT_MAX) return MEMORY_BANK_BAD_RANGE;
    object=&memory_bank_objects[object_id];
    if(!object->used) return MEMORY_BANK_NOT_FOUND;
    if(size>object->size) return MEMORY_BANK_BAD_RANGE;
    needed=(unsigned char)(size>>14);if(size&0x3FFFU) ++needed;
    while(object->bank_count>needed) {
        bank=object->banks[--object->bank_count];
        memory_bank_object_release_bank(bank);memory_bank_bitmap_clear(bank);
        object->banks[object->bank_count]=0;
    }
    object->size=size;return MEMORY_BANK_OK;
#endif
}

static unsigned char memory_bank_object_transfer(unsigned char object_id,
                                      unsigned int offset,
                                      unsigned char* buffer,
                                      unsigned int length,
                                      unsigned int* bytes_read,unsigned char writing) {
#if defined(JRE8BOS_STAGE0) || !MEMORY_BANK_HAS_BACKEND
    (void)object_id;
    (void)offset;
    (void)buffer;
    (void)length;
    (void)writing;
    if (bytes_read != 0) {
        *bytes_read = 0;
    }
    return MEMORY_BANK_UNSUPPORTED;
#else
    memory_bank_object_info_t* object;
    unsigned int count = 0;
    /* Keep the computed high byte observable. The current Z80 SO3 optimizer
     * otherwise drops its reload in the 16-bit EOF comparison: available
     * $7E00 versus length $0100 incorrectly clips a 256-byte read to $7E00.
     * Reuse one calculation for write validation and read clipping. */
    volatile unsigned int available;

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
    available=object->size-offset;
    /* Validate the entire write before touching any bank. Legacy reads still
     * clip at object EOF; writes must never silently truncate an edit. */
    if(writing && (length>available ||
       !memory_bank_buffer_outside_window(buffer,length) ||
       (length && ((unsigned int)(offset+length-1)>>14)>=object->bank_count)))
        return MEMORY_BANK_BAD_RANGE;
    if (length > available) {
        length = available;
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

        if(writing) {
            status=memory_bank_write_raw(object->banks[bank_index],bank_offset,&buffer[count],chunk);
            chunk_read=chunk;
        } else status = memory_bank_read_chunk(object->banks[bank_index],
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

unsigned char memory_bank_object_read(unsigned char id,unsigned int offset,
    unsigned char* buffer,unsigned int length,unsigned int* count) {
    return memory_bank_object_transfer(id,offset,buffer,length,count,0);
}
unsigned char memory_bank_object_write(unsigned char id,unsigned int offset,
    const unsigned char* buffer,unsigned int length,unsigned int* count) {
    return memory_bank_object_transfer(id,offset,(unsigned char*)buffer,length,count,1);
}
