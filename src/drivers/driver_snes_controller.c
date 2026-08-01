#include "driver_snes_controller.h"

static void snes_delay(snes_controller_driver_t* driver) {
    if (driver->delay != 0) {
        driver->delay(driver->context);
    }
}

void snes_controller_init(snes_controller_driver_t* driver) {
    driver->set_latch(driver->context, 0);
    driver->set_clock(driver->context, 0);
}

unsigned int snes_controller_read_buttons(snes_controller_driver_t* driver) {
    unsigned char bit;
    unsigned int buttons = 0;
    unsigned int mask = 1;

    driver->set_latch(driver->context, 1);
    snes_delay(driver);
    driver->set_latch(driver->context, 0);
    snes_delay(driver);

    for (bit = 0; bit < 16; bit++) {
        if (!driver->read_data(driver->context)) {
            buttons |= mask;
        }

        driver->set_clock(driver->context, 1);
        snes_delay(driver);
        driver->set_clock(driver->context, 0);
        snes_delay(driver);

        mask = (unsigned int)(mask << 1);
    }

    return buttons;
}
