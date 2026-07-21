#include "app_common.h"

#if defined(_Z80)
#define PLATFORM_NAME "Z80"
#elif defined(_6502)
#define PLATFORM_NAME "6502"
#else
#define PLATFORM_NAME "unknown"
#endif

void transient_main(void) {
    app_puts("Hello from ");
    app_puts(PLATFORM_NAME);
    app_puts(" HELLO.COM\n");
    app_puts("BDOS ");
    app_put_dec16(app_get_version());
    app_puts("\n");
}
