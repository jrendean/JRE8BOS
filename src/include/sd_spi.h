#ifndef SD_SPI_H
#define SD_SPI_H

typedef enum {
    SD_SPI_OK = 0,
    SD_SPI_ERR_NO_CARD,
    SD_SPI_ERR_TIMEOUT,
    SD_SPI_ERR_R1,
    SD_SPI_ERR_TOKEN
} sd_spi_status_t;

void sd_spi_reset(void);
sd_spi_status_t sd_spi_init(void);
sd_spi_status_t sd_spi_read_block(unsigned int lba, unsigned char* buffer);
sd_spi_status_t sd_spi_last_status(void);
unsigned char sd_spi_is_initialized(void);
unsigned char sd_spi_is_high_capacity(void);
unsigned char sd_spi_last_cmd(void);
unsigned char sd_spi_last_r1(void);
unsigned char sd_spi_last_token(void);

#endif