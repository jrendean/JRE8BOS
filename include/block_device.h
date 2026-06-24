#ifndef BLOCK_DEVICE_H
#define BLOCK_DEVICE_H

#define BLOCK_SIZE 512

typedef enum {
    BD_OK = 0,
    BD_ERR_MEDIA,
    BD_ERR_IO,
    BD_ERR_TIMEOUT
} block_device_status_t;

block_device_status_t block_device_init(void);
block_device_status_t block_device_read(unsigned int lba, unsigned char* buffer);
unsigned char block_device_is_ready(void);

#endif
