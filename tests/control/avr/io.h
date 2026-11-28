#ifndef TEST_AVR_IO_H
#define TEST_AVR_IO_H
/* Register placeholders for executing production protocol logic under sim65.
 * They do not model AVR instructions, GPIO edges, PS/2 clocks or interrupts. */
static volatile unsigned char SREG, PORTA, PORTB, DDRA, DDRB;
#ifdef TEST_PS2_TX
unsigned char test_mouse_pins(void);
unsigned char test_keyboard_pins(void);
#define PINA test_mouse_pins()
#define PINB test_keyboard_pins()
#else
static volatile unsigned char PINA, PINB;
#endif
static volatile unsigned char CLKPR, GIMSK, GIFR, PCMSK0, PCMSK1;
#define CLKPCE 7
#define PCIE0 4
#define PCIE1 5
#define PCIF 5
#define PCINT6 6
#define PCINT12 4
#endif
