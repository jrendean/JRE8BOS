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
    BLOCK_DEVICE_BACKEND_VERA_SD = 0
} block_device_backend_t;

block_device_status_t block_device_init(void);
block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer);
block_device_status_t block_device_write(unsigned int lba, const unsigned char* buffer);
unsigned char block_device_is_ready(void);
unsigned char block_device_set_backend(block_device_backend_t backend);
block_device_backend_t block_device_get_backend(void);
unsigned char block_device_is_high_capacity(void);
void block_device_assume_ready(unsigned char high_capacity);

#endif
