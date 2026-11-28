#include "app_serial_debug.h"
#include "app_platform_serial.h"
unsigned char app_serial_debug_write(const char* text, unsigned int budget) {
    if (!text) return 0;
    while (*text) {
        if (!budget) return 0;
        --budget;
        if (app_platform_serial_ready()) app_platform_serial_putc((unsigned char)*text++);
    }
    return 1;
}
