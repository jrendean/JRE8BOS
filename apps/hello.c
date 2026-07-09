#include "jre_util.h"

#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif

void transient_main(void) {
    jre_console_puts("Hello from ");
    jre_console_puts(SYSTEM_NAME);
    jre_console_puts(" HELLO.COM\n");
}
