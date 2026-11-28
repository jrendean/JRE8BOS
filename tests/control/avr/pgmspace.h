#ifndef TEST_AVR_PGMSPACE_H
#define TEST_AVR_PGMSPACE_H
#define PROGMEM
#define pgm_read_byte(address) (*(const unsigned char*)(address))
#endif
