#ifndef SPI_GPIO_H
#define SPI_GPIO_H

typedef void (*spi_gpio_set_line_fn)(void* context, unsigned char level);
typedef unsigned char (*spi_gpio_read_line_fn)(void* context);
typedef void (*spi_gpio_delay_fn)(void* context);

typedef struct {
    void* context;
    spi_gpio_set_line_fn set_cs;
    spi_gpio_set_line_fn set_clk;
    spi_gpio_set_line_fn set_mosi;
    spi_gpio_read_line_fn read_miso;
    spi_gpio_delay_fn delay_half_cycle;
} spi_gpio_t;

void spi_gpio_init(spi_gpio_t* bus);
void spi_gpio_set_cs(spi_gpio_t* bus, unsigned char level);
unsigned char spi_gpio_transfer(spi_gpio_t* bus, unsigned char tx_byte);

#endif