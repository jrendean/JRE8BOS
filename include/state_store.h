#ifndef STATE_STORE_H
#define STATE_STORE_H

typedef unsigned char state_key_t;

void state_store_init(void);
int state_store_ensure_u8(state_key_t key, unsigned char default_value, volatile unsigned char** out_slot);
int state_store_get_u8(state_key_t key, unsigned char* out_value);
int state_store_set_u8(state_key_t key, unsigned char value);
unsigned int state_store_base_address(void);
unsigned char state_store_count(void);

#endif
