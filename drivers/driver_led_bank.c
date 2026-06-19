#include "driver_led_bank.h"

void led_bank_init(led_bank_driver_t* driver) {
    driver->state = driver->initial_state;
    driver->apply(driver->state);
}

unsigned char led_bank_count(const led_bank_driver_t* driver) {
    return driver->count;
}

void led_bank_set(led_bank_driver_t* driver, unsigned char led, unsigned char on) {
    unsigned char mask;

    if (led == 0 || led > driver->count) {
        return;
    }

    mask = driver->masks[led - 1];

    if (on) {
        driver->state |= mask;
    } else {
        driver->state &= (unsigned char)~mask;
    }

    driver->apply(driver->state);
}
