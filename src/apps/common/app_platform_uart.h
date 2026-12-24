#ifndef APP_PLATFORM_UART_H
#define APP_PLATFORM_UART_H
/* Raw UART transport: retain the resident baud/FIFO configuration, and never
 * translate bytes or draw them on VERA. Caller owns the input stream. */
void app_uart_bind(void);
unsigned char app_uart_get(void);
/* APP_UART_NONBLOCKING: return zero without changing *value when idle. */
unsigned char app_uart_try_get(unsigned char* value);
void app_uart_put(unsigned char value);
/* Drain the transmitter before changing divisor latches. Bind saves the
 * original divisor/LCR; restore returns the resident console configuration. */
void app_uart_set_divisor(unsigned char divisor);
void app_uart_restore(void);
#endif
