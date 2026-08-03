#include "driver_input_adapter.h"

static void input_adapter_delay(input_adapter_driver_t* driver) {
    if (driver->delay != 0) {
        driver->delay(driver->context);
    }
}

static unsigned char input_adapter_read_byte(input_adapter_driver_t* driver) {
    unsigned char bit;
    unsigned char value = 0;
    unsigned char mask = 1;

    for (bit = 0; bit < 8; bit++) {
        if (driver->read_data(driver->context)) {
            value = (unsigned char)(value | mask);
        }

        driver->set_clock(driver->context, 1);
        input_adapter_delay(driver);
        driver->set_clock(driver->context, 0);
        input_adapter_delay(driver);

        mask = (unsigned char)(mask << 1);
    }

    return value;
}

void input_adapter_init(input_adapter_driver_t* driver) {
    driver->set_latch(driver->context, 0);
    driver->set_clock(driver->context, 0);
}

unsigned char input_adapter_ready(input_adapter_driver_t* driver) {
    if (driver->read_ready == 0) {
        return 1;
    }

    return driver->read_ready(driver->context);
}

void input_adapter_read_message(input_adapter_driver_t* driver,
                                input_adapter_message_t* message) {
    unsigned char delay;

    driver->set_latch(driver->context, 1);
    for (delay = 0; delay < 8; delay++) {
        input_adapter_delay(driver);
    }

    message->type = input_adapter_read_byte(driver);
    message->device = input_adapter_read_byte(driver);
    message->value_lo = input_adapter_read_byte(driver);
    message->value_hi = input_adapter_read_byte(driver);

    driver->set_latch(driver->context, 0);
    input_adapter_delay(driver);
}
