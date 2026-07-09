#include "bios.h"

#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif

static void hello_puts(const char* s) {
    while (*s != '\0') {
        if (*s == '\n') {
            bios_console_putc('\r');
        }
        bios_console_putc(*s++);
    }
}

void transient_main(void) {
    hello_puts("Hello from ");
    hello_puts(SYSTEM_NAME);
    hello_puts(" HELLO.COM\n");
}
