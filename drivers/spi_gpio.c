#include "spi_gpio.h"

static void spi_gpio_delay(spi_gpio_t* bus) {
    if (bus != 0 && bus->delay_half_cycle != 0) {
        bus->delay_half_cycle(bus->context);
    }
}

void spi_gpio_init(spi_gpio_t* bus) {
    if (bus == 0) {
        return;
    }

    if (bus->set_cs != 0) {
        bus->set_cs(bus->context, 1);
    }
    if (bus->set_clk != 0) {
        bus->set_clk(bus->context, 0);
    }
    if (bus->set_mosi != 0) {
        bus->set_mosi(bus->context, 1);
    }

    spi_gpio_delay(bus);
}

void spi_gpio_set_cs(spi_gpio_t* bus, unsigned char level) {
    if (bus == 0 || bus->set_cs == 0) {
        return;
    }

    bus->set_cs(bus->context, level ? 1 : 0);
    spi_gpio_delay(bus);
}

unsigned char spi_gpio_transfer(spi_gpio_t* bus, unsigned char tx_byte) {
    unsigned char rx_byte = 0;
    unsigned char bit;

    if (bus == 0) {
        return 0;
    }

    for (bit = 0; bit < 8; bit++) {
        if (bus->set_mosi != 0) {
            bus->set_mosi(bus->context, (unsigned char)((tx_byte & 0x80) != 0));
        }

        spi_gpio_delay(bus);
        if (bus->set_clk != 0) {
            bus->set_clk(bus->context, 1);
        }
        spi_gpio_delay(bus);

        rx_byte = (unsigned char)(rx_byte << 1);
        if (bus->read_miso != 0 && bus->read_miso(bus->context) != 0) {
            rx_byte |= 0x01;
        }

        if (bus->set_clk != 0) {
            bus->set_clk(bus->context, 0);
        }
        spi_gpio_delay(bus);

        tx_byte = (unsigned char)(tx_byte << 1);
    }

    return rx_byte;
}