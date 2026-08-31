#ifndef APP_PLATFORM_BANK_H
#define APP_PLATFORM_BANK_H

#include "memory_control.h"

unsigned char app_platform_bank_select(unsigned char bank);
void app_platform_bank_flat(void);
unsigned char app_platform_bank_read_byte(unsigned char bank,
                                          unsigned int offset,
                                          unsigned char* value);
unsigned char app_platform_bank_write_byte(unsigned char bank,
                                           unsigned int offset,
                                           unsigned char value);
unsigned char app_platform_bank_read(unsigned char bank,
                                     unsigned int offset,
                                     unsigned char* buffer,
                                     unsigned int length,
                                     unsigned int* bytes_read);
fat_status_t app_platform_bank_file_read(unsigned char bank,
                                         unsigned int offset,
                                         unsigned char handle,
                                         unsigned int max_bytes,
                                         unsigned int* bytes_read);

#endif
