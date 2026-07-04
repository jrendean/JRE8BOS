#include "state_store.h"

#define STATE_STORE_MAGIC_0 0x53
#define STATE_STORE_MAGIC_1 0x54
#define STATE_STORE_VERSION 0x01
#define STATE_STORE_HEADER_SIZE 4
#define STATE_STORE_ENTRY_SIZE 2
#define STATE_STORE_MAX_ENTRIES ((STATE_STORE_REGION_SIZE - STATE_STORE_HEADER_SIZE) / STATE_STORE_ENTRY_SIZE)
#define STATE_STORE_REGION_SIZE 0x0040U

static unsigned char state_store_fallback[STATE_STORE_REGION_SIZE];

static volatile unsigned char* state_store_base_ptr(void) {
    return (volatile unsigned char*)&state_store_fallback[0];
}

static unsigned char state_store_read_count(void) {
    return state_store_base_ptr()[3];
}

static void state_store_write_count(unsigned char count) {
    state_store_base_ptr()[3] = count;
}

static int state_store_find_entry(state_key_t key, unsigned char* out_index) {
    volatile unsigned char* base = state_store_base_ptr();
    unsigned char count = state_store_read_count();
    unsigned char i;

    if (count > STATE_STORE_MAX_ENTRIES) {
        return 0;
    }

    for (i = 0; i < count; i++) {
        unsigned int entry = (unsigned int)STATE_STORE_HEADER_SIZE + ((unsigned int)i * STATE_STORE_ENTRY_SIZE);
        if (base[entry] == key) {
            *out_index = i;
            return 1;
        }
    }

    return 0;
}

void state_store_init(void) {
    volatile unsigned char* base = state_store_base_ptr();

    if (base[0] == STATE_STORE_MAGIC_0 &&
        base[1] == STATE_STORE_MAGIC_1 &&
        base[2] == STATE_STORE_VERSION) {
        if (base[3] <= STATE_STORE_MAX_ENTRIES) {
            return;
        }
    }

    base[0] = STATE_STORE_MAGIC_0;
    base[1] = STATE_STORE_MAGIC_1;
    base[2] = STATE_STORE_VERSION;
    base[3] = 0;
}

int state_store_ensure_u8(state_key_t key, unsigned char default_value, volatile unsigned char** out_slot) {
    volatile unsigned char* base;
    unsigned char index;
    unsigned char count;
    unsigned int entry;

    state_store_init();
    base = state_store_base_ptr();

    if (state_store_find_entry(key, &index)) {
        entry = (unsigned int)STATE_STORE_HEADER_SIZE + ((unsigned int)index * STATE_STORE_ENTRY_SIZE);
        *out_slot = &base[entry + 1];
        return 1;
    }

    count = state_store_read_count();
    if (count >= STATE_STORE_MAX_ENTRIES) {
        return 0;
    }

    entry = (unsigned int)STATE_STORE_HEADER_SIZE + ((unsigned int)count * STATE_STORE_ENTRY_SIZE);
    base[entry] = key;
    base[entry + 1] = default_value;
    state_store_write_count((unsigned char)(count + 1));

    *out_slot = &base[entry + 1];
    return 1;
}

int state_store_get_u8(state_key_t key, unsigned char* out_value) {
    volatile unsigned char* base;
    unsigned char index;
    unsigned int entry;

    state_store_init();
    base = state_store_base_ptr();

    if (!state_store_find_entry(key, &index)) {
        return 0;
    }

    entry = (unsigned int)STATE_STORE_HEADER_SIZE + ((unsigned int)index * STATE_STORE_ENTRY_SIZE);
    *out_value = base[entry + 1];
    return 1;
}

int state_store_set_u8(state_key_t key, unsigned char value) {
    volatile unsigned char* slot;

    if (!state_store_ensure_u8(key, value, &slot)) {
        return 0;
    }

    *slot = value;
    return 1;
}

unsigned int state_store_base_address(void) {
    return (unsigned int)(unsigned long)state_store_base_ptr();
}

unsigned char state_store_count(void) {
    state_store_init();
    return state_store_read_count();
}
