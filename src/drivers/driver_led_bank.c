#include "driver_led_bank.h"

void led_bank_init(led_bank_driver_t* driver) {
    driver->apply(driver->initial_state);
}

unsigned char led_bank_count(const led_bank_driver_t* driver) {
    return driver->count;
}

void led_bank_set(led_bank_driver_t* driver, unsigned char led, unsigned char on) {
    unsigned char mask;
    unsigned char state;

    if (led == 0 || led > driver->count) {
        return;
    }

    mask = driver->masks[led - 1];
    state = driver->read();

    if (on) {
        state |= mask;
    } else {
        state &= (unsigned char)~mask;
    }

    driver->apply(state);
}
