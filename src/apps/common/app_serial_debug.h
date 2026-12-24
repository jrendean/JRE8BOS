#ifndef APP_SERIAL_DEBUG_H
#define APP_SERIAL_DEBUG_H

/* Optional diagnostics: UART only, no VERA/console calls. Total register-poll
 * budget bounds a disconnected/stalled transmitter. False may mean partial
 * output; there is no implicit flush or retry. */
unsigned char app_serial_debug_write(const char* text, unsigned int budget);

#endif
