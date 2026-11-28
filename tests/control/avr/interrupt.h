#ifndef TEST_AVR_INTERRUPT_H
#define TEST_AVR_INTERRUPT_H
#define cli() (SREG &= 0x7F)
#define sei() (SREG |= 0x80)
#define ISR(vector) void vector(void)
#endif
