#ifndef APP_PLATFORM_BANK_H
#define APP_PLATFORM_BANK_H

#include "memory_control.h"

/* Raw diagnostic backend, not catalog ownership. Select only validates a bank;
 * accessors map temporarily and restore flat RAM. On Z80 their code/callees
 * and stack must remain outside the bank window (BANK links this module first).
 * Byte reads publish after unmapping, so their output may be normal high BSS.
 * Bulk-read buffers must lie wholly outside $4000-$7FFF. */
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
