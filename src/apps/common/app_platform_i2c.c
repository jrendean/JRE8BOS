#include "app_platform_i2c.h"

#define PPI_PORT_B 1
#define PPI_PORT_C 2
#define PPI_CONTROL 3
#define PPI_SHARED_MODE 0x81
#define I2C_SCL_DRIVE 0x01
#define I2C_SDA_DRIVE 0x02
#define I2C_SDA_SENSE 0x04
#define I2C_SCL_SENSE 0x08
#define I2C_DELAY_READS 32

#if defined(_6502)
#define MMIO8(address) (*((volatile unsigned char*)(address)))
#define PPI_BASE 0xFE40

static unsigned char ppi_read(unsigned char reg) {
    return MMIO8(PPI_BASE + reg);
}

static void ppi_write(unsigned char reg, unsigned char value) {
    MMIO8(PPI_BASE + reg) = value;
}
#elif defined(_Z80)
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;

#define PPI_BASE 0x40

static unsigned char ppi_read(unsigned char reg) {
    return z80_io_read_asm((unsigned char)(PPI_BASE + reg));
}

static void ppi_write(unsigned char reg, unsigned char value) {
    z80_io_write_asm(((unsigned int)(PPI_BASE + reg) << 8) | value);
}
#endif

static unsigned char port_b_shadow;

static void i2c_commit(void) {
    ppi_write(PPI_PORT_B, port_b_shadow);
}

static void i2c_scl_drive_low(void* context) {
    (void)context;
    port_b_shadow &= (unsigned char)~I2C_SCL_DRIVE;
    i2c_commit();
}

static void i2c_scl_release(void* context) {
    (void)context;
    port_b_shadow |= I2C_SCL_DRIVE;
    i2c_commit();
}

static void i2c_sda_drive_low(void* context) {
    (void)context;
    port_b_shadow &= (unsigned char)~I2C_SDA_DRIVE;
    i2c_commit();
}

static void i2c_sda_release(void* context) {
    (void)context;
    port_b_shadow |= I2C_SDA_DRIVE;
    i2c_commit();
}

static unsigned char i2c_scl_read(void* context) {
    (void)context;
    return (unsigned char)((ppi_read(PPI_PORT_C) & I2C_SCL_SENSE) != 0);
}

static unsigned char i2c_sda_read(void* context) {
    (void)context;
    return (unsigned char)((ppi_read(PPI_PORT_C) & I2C_SDA_SENSE) != 0);
}

static void i2c_bus_delay(void* context) {
    unsigned char delay;

    (void)context;
    for (delay = 0; delay < I2C_DELAY_READS; delay++) {
        (void)ppi_read(PPI_PORT_C);
    }
}

void app_platform_i2c_init(i2c_bus_t* bus) {
    port_b_shadow = ppi_read(PPI_PORT_B);
    ppi_write(PPI_CONTROL, PPI_SHARED_MODE);
    port_b_shadow |= (unsigned char)(I2C_SCL_DRIVE | I2C_SDA_DRIVE);
    i2c_commit();

    bus->context = 0;
    bus->scl_drive_low = i2c_scl_drive_low;
    bus->scl_release = i2c_scl_release;
    bus->sda_drive_low = i2c_sda_drive_low;
    bus->sda_release = i2c_sda_release;
    bus->scl_read = i2c_scl_read;
    bus->sda_read = i2c_sda_read;
    bus->delay = i2c_bus_delay;
}
