#include "i2c.h"

#define I2C_CLOCK_TIMEOUT 255

static void i2c_delay(i2c_bus_t* bus) {
    bus->delay(bus->context);
}

static void i2c_read_data_settle(i2c_bus_t* bus) {
    unsigned char count;

    /* Allow the target time to present its next bit while SCL is low. */
    for (count = 0; count < 4; count++) {
        i2c_delay(bus);
    }
}

static i2c_status_t i2c_wait_scl_high(i2c_bus_t* bus) {
    unsigned int timeout = I2C_CLOCK_TIMEOUT;

    while (!bus->scl_read(bus->context)) {
        if (timeout == 0) {
            return I2C_ERR_TIMEOUT;
        }
        timeout--;
        i2c_delay(bus);
    }
    return I2C_OK;
}

static i2c_status_t i2c_raise_scl(i2c_bus_t* bus) {
    bus->scl_release(bus->context);
    if (i2c_wait_scl_high(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }
    i2c_delay(bus);
    return I2C_OK;
}

i2c_status_t i2c_recover(i2c_bus_t* bus) {
    unsigned char pulse;

    bus->sda_release(bus->context);
    bus->scl_release(bus->context);
    if (i2c_wait_scl_high(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }

    for (pulse = 0; pulse < 9 && !bus->sda_read(bus->context); pulse++) {
        bus->scl_drive_low(bus->context);
        i2c_delay(bus);
        if (i2c_raise_scl(bus) != I2C_OK) {
            return I2C_ERR_TIMEOUT;
        }
    }
    if (!bus->sda_read(bus->context)) {
        return I2C_ERR_BUS;
    }

    bus->sda_drive_low(bus->context);
    i2c_delay(bus);
    bus->sda_release(bus->context);
    i2c_delay(bus);
    return bus->sda_read(bus->context) ? I2C_OK : I2C_ERR_BUS;
}

i2c_status_t i2c_init(i2c_bus_t* bus) {
    bus->sda_release(bus->context);
    bus->scl_release(bus->context);
    if (i2c_wait_scl_high(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }
    if (!bus->sda_read(bus->context)) {
        return i2c_recover(bus);
    }
    return I2C_OK;
}

i2c_status_t i2c_start(i2c_bus_t* bus) {
    i2c_status_t status = i2c_init(bus);

    if (status != I2C_OK) {
        return status;
    }
    bus->sda_drive_low(bus->context);
    i2c_delay(bus);
    bus->scl_drive_low(bus->context);
    i2c_delay(bus);
    return I2C_OK;
}

i2c_status_t i2c_restart(i2c_bus_t* bus) {
    bus->sda_release(bus->context);
    i2c_delay(bus);
    if (i2c_raise_scl(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }
    if (!bus->sda_read(bus->context)) {
        return I2C_ERR_BUS;
    }
    bus->sda_drive_low(bus->context);
    i2c_delay(bus);
    bus->scl_drive_low(bus->context);
    i2c_delay(bus);
    return I2C_OK;
}

i2c_status_t i2c_stop(i2c_bus_t* bus) {
    bus->sda_drive_low(bus->context);
    i2c_delay(bus);
    if (i2c_raise_scl(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }
    bus->sda_release(bus->context);
    i2c_delay(bus);
    return bus->sda_read(bus->context) ? I2C_OK : I2C_ERR_BUS;
}

i2c_status_t i2c_write_byte(i2c_bus_t* bus, unsigned char value) {
    unsigned char bit;
    unsigned char ack_received;

    for (bit = 0; bit < 8; bit++) {
        if ((value & 0x80) != 0) {
            bus->sda_release(bus->context);
        } else {
            bus->sda_drive_low(bus->context);
        }
        i2c_delay(bus);
        if (i2c_raise_scl(bus) != I2C_OK) {
            return I2C_ERR_TIMEOUT;
        }
        bus->scl_drive_low(bus->context);
        i2c_delay(bus);
        value = (unsigned char)(value << 1);
    }

    bus->sda_release(bus->context);
    i2c_delay(bus);
    if (i2c_raise_scl(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }
    ack_received = (unsigned char)!bus->sda_read(bus->context);
    bus->scl_drive_low(bus->context);
    i2c_delay(bus);
    return ack_received ? I2C_OK : I2C_ERR_NACK;
}

i2c_status_t i2c_read_byte(i2c_bus_t* bus, unsigned char* value, unsigned char ack) {
    unsigned char bit;

    *value = 0;
    bus->sda_release(bus->context);
    i2c_read_data_settle(bus);
    for (bit = 0; bit < 8; bit++) {
        *value = (unsigned char)(*value << 1);
        bus->scl_release(bus->context);
        i2c_read_data_settle(bus);
        /* Read clocks must honor the same bounded stretch wait as writes. */
        if (i2c_wait_scl_high(bus) != I2C_OK) {
            return I2C_ERR_TIMEOUT;
        }
        if (bus->sda_read(bus->context)) {
            *value |= 1;
        }
        bus->scl_drive_low(bus->context);
        i2c_read_data_settle(bus);
    }

    if (ack) {
        bus->sda_drive_low(bus->context);
    } else {
        bus->sda_release(bus->context);
    }
    i2c_delay(bus);
    if (i2c_raise_scl(bus) != I2C_OK) {
        return I2C_ERR_TIMEOUT;
    }
    bus->scl_drive_low(bus->context);
    bus->sda_release(bus->context);
    i2c_delay(bus);
    return I2C_OK;
}
