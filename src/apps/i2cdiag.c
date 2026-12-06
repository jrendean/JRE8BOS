#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_platform_i2c.h"

#define RTC_WRITE 0xDE
#define RTC_READ  0xDF

static void settle(i2c_bus_t* bus) {
    unsigned char count;
    for (count = 0; count < 4; count++) bus->delay(bus->context);
}

static void print_lines(i2c_bus_t* bus, const char* label) {
    app_puts(label); app_puts(" SCL=");
    app_putc(bus->scl_read(bus->context) ? '1' : '0');
    app_puts(" SDA="); app_putc(bus->sda_read(bus->context) ? '1' : '0');
    app_putc('\n');
}

static i2c_status_t raw_write(i2c_bus_t* bus, unsigned char reg,
                              unsigned char value) {
    i2c_status_t status = i2c_start(bus);
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_WRITE);
    if (status == I2C_OK) status = i2c_write_byte(bus, reg);
    if (status == I2C_OK) status = i2c_write_byte(bus, value);
    (void)i2c_stop(bus);
    return status;
}

static i2c_status_t raw_read(i2c_bus_t* bus, unsigned char reg,
                             unsigned char* value) {
    i2c_status_t status = i2c_start(bus);
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_WRITE);
    if (status == I2C_OK) status = i2c_write_byte(bus, reg);
    if (status == I2C_OK) status = i2c_restart(bus);
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_READ);
    if (status == I2C_OK) status = i2c_read_byte(bus, value, 0);
    (void)i2c_stop(bus);
    return status;
}

static i2c_status_t raw_read_stop_start(i2c_bus_t* bus, unsigned char reg,
                                        unsigned char* value) {
    i2c_status_t status = i2c_start(bus);
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_WRITE);
    if (status == I2C_OK) status = i2c_write_byte(bus, reg);
    if (status == I2C_OK) status = i2c_stop(bus); else (void)i2c_stop(bus);
    if (status == I2C_OK) status = i2c_start(bus);
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_READ);
    if (status == I2C_OK) status = i2c_read_byte(bus, value, 0);
    (void)i2c_stop(bus);
    return status;
}

static i2c_status_t trace_read(i2c_bus_t* bus, unsigned char reg,
                               unsigned char* before, unsigned char* high,
                               unsigned char* after) {
    unsigned char bit;
    i2c_status_t status = i2c_start(bus);
    *before = 0; *high = 0; *after = 0;
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_WRITE);
    if (status == I2C_OK) status = i2c_write_byte(bus, reg);
    if (status == I2C_OK) status = i2c_restart(bus);
    if (status == I2C_OK) status = i2c_write_byte(bus, RTC_READ);
    if (status != I2C_OK) { (void)i2c_stop(bus); return status; }
    bus->sda_release(bus->context); settle(bus);
    for (bit = 0; bit < 8; bit++) {
        *before = (unsigned char)((*before << 1) |
                  (bus->sda_read(bus->context) ? 1 : 0));
        bus->scl_release(bus->context); settle(bus);
        if (!bus->scl_read(bus->context)) { (void)i2c_stop(bus); return I2C_ERR_TIMEOUT; }
        *high = (unsigned char)((*high << 1) |
                (bus->sda_read(bus->context) ? 1 : 0));
        bus->scl_drive_low(bus->context); settle(bus);
        *after = (unsigned char)((*after << 1) |
                 (bus->sda_read(bus->context) ? 1 : 0));
    }
    bus->sda_release(bus->context); settle(bus);
    bus->scl_release(bus->context); settle(bus);
    bus->scl_drive_low(bus->context); settle(bus);
    return i2c_stop(bus);
}

static unsigned char run_diagnostic(i2c_bus_t* bus) {
    unsigned char address, found = 0, rtc_found = 0;
    unsigned char saved, repeated = 0, stopped = 0, before, high, after;
    unsigned char verified = 1;
    i2c_status_t status;

    bus->scl_release(bus->context); bus->sda_release(bus->context); settle(bus);
    print_lines(bus, "Idle     ");
    bus->scl_drive_low(bus->context); settle(bus); print_lines(bus, "SCL low  ");
    bus->scl_release(bus->context); settle(bus);
    bus->sda_drive_low(bus->context); settle(bus); print_lines(bus, "SDA low  ");
    bus->sda_release(bus->context); settle(bus);

    app_puts("ACK addresses:");
    for (address = 0x08; address <= 0x77; address++) {
        status = i2c_start(bus);
        if (status != I2C_OK) { app_puts(" bus error\n"); return 0; }
        status = i2c_write_byte(bus, (unsigned char)(address << 1));
        (void)i2c_stop(bus);
        if (status == I2C_OK) {
            app_putc(' '); app_put_hex8(address); found = 1;
            if (address == 0x6F) rtc_found = 1;
        }
    }
    if (!found) app_puts(" none");
    app_putc('\n');
    if (!rtc_found) return 1;

    if (raw_read(bus, 0x20, &saved) != I2C_OK ||
        raw_write(bus, 0x20, 0xA5) != I2C_OK) {
        app_puts("RTC SRAM setup error\n"); return 0;
    }
    status = raw_read(bus, 0x20, &repeated);
    if (status != I2C_OK) verified = 0;
    app_puts("SRAM repeated START: wrote A5 read ");
    if (status == I2C_OK) app_put_hex8(repeated); else app_puts("error");
    app_putc('\n');
    status = raw_read_stop_start(bus, 0x20, &stopped);
    if (status != I2C_OK) verified = 0;
    app_puts("SRAM STOP/START:    wrote A5 read ");
    if (status == I2C_OK) app_put_hex8(stopped); else app_puts("error");
    app_putc('\n');
    if (trace_read(bus, 0x20, &before, &high, &after) == I2C_OK) {
        app_puts("SDA before/high/after: "); app_put_hex8(before); app_putc(' ');
        app_put_hex8(high); app_putc(' '); app_put_hex8(after); app_putc('\n');
    } else app_puts("SDA phase trace: error\n");
    if (raw_write(bus, 0x20, saved) != I2C_OK) verified = 0;
    return (unsigned char)(verified && repeated == 0xA5 && stopped == 0xA5);
}

static void usage(void) {
    app_puts("Usage: i2c\n");
    app_puts("       i2c /mfp [high|low]\n");
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    i2c_bus_t bus;
    i2c_status_t status;
    unsigned char value;

    app_platform_i2c_init(&bus);
    if (argc == 1) {
        if (run_diagnostic(&bus)) app_exit_success(); else app_exit(1);
        return;
    }
    if (argc == 3 && app_strcmp(argv[1], "/mfp") == 0) {
        if (app_strcmp(argv[2], "high") == 0) value = 0x80;
        else if (app_strcmp(argv[2], "low") == 0) value = 0;
        else { usage(); app_exit(1); return; }
        status = raw_write(&bus, 0x07, value);
        if (status != I2C_OK) { app_puts("I2C: MFP write error\n"); app_exit(1); return; }
        app_puts("MFP commanded "); app_puts(value ? "high\n" : "low\n");
        app_exit_success(); return;
    }
    usage(); app_exit(1);
}
