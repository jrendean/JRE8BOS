#include "commands.h"
#include "console.h"
#include "os.h"

#define SYSTEM_INPUT_BUFFER 96

#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif

void system_main(void) {
    char buffer[SYSTEM_INPUT_BUFFER];

    os_init();
    console_init();
    (void)console_autodetect_output();
    console_puts("JRE8BOS (" SYSTEM_NAME ") system\n");
    while (1) {
        console_puts("$ ");
        console_getline(buffer, SYSTEM_INPUT_BUFFER);
        commands_execute(buffer);
    }
}
