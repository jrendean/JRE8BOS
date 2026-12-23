#ifndef APP_PLATFORM_UART_H
#define APP_PLATFORM_UART_H
/* Raw UART transport: retain the resident baud/FIFO configuration, and never
 * translate bytes or draw them on VERA. Caller owns the input stream. */
void app_uart_bind(void);
unsigned char app_uart_get(void);
void app_uart_put(unsigned char value);
#endif
