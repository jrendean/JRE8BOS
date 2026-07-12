#ifndef BLOCK_DEVICE_H
#define BLOCK_DEVICE_H

#define BLOCK_SIZE 512

typedef enum {
    BD_OK = 0,
    BD_ERR_MEDIA,
    BD_ERR_IO,
    BD_ERR_TIMEOUT
} block_device_status_t;

typedef enum {
    BLOCK_DEVICE_BACKEND_SD_SPI = 0,
    BLOCK_DEVICE_BACKEND_VERA_SD = 1
} block_device_backend_t;

block_device_status_t block_device_init(void);
block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer);
unsigned char block_device_is_ready(void);
unsigned char block_device_set_backend(block_device_backend_t backend);
block_device_backend_t block_device_get_backend(void);

#endif
