#ifndef DRIVER_LED_BANK_H
#define DRIVER_LED_BANK_H

typedef void (*led_bank_apply_fn)(unsigned char state);
typedef unsigned char (*led_bank_read_fn)(void);

typedef struct {
    unsigned char count;
    const unsigned char* masks;
    unsigned char initial_state;
    led_bank_read_fn read;
    led_bank_apply_fn apply;
} led_bank_driver_t;

void led_bank_init(led_bank_driver_t* driver);
unsigned char led_bank_count(const led_bank_driver_t* driver);
void led_bank_set(led_bank_driver_t* driver, unsigned char led, unsigned char on);

#endif
