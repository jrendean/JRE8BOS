#include "app_common.h"

#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif

void transient_main(void) {
    app_puts("Hello from ");
    app_puts(SYSTEM_NAME);
    app_puts(" HELLO.COM\n");
    app_puts("BDOS ");
    app_put_hex16(bdos_get_version());
    app_puts("\n");
}
