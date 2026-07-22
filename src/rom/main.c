#include "console.h"
#include "commands.h"
#include "boot_services.h"

#define INPUT_BUFFER 64

#if defined(_Z80)
#define PLATFORM_NAME "Z80"
#elif defined(_6502)
#define PLATFORM_NAME "6502"
#else
#define PLATFORM_NAME "unknown"
#endif

int main(void) {
    console_init();
    console_puts("\033[2J\033[HJRE8BOS (" PLATFORM_NAME ")\r\n");

    platform_spi_init();
    boot_vera_init();

    if (console_autodetect_output()) {
        console_puts("VERA ok\n");
    } else {
        console_puts("VERA none\n");
    }

    (void)console_set_output(CONSOLE_OUTPUT_SERIAL);
    (void)commands_boot_system();
    console_run();
    return 0;
}

void console_run(void) {
    char buffer[INPUT_BUFFER];

    while (1) {
        console_puts("> ");
        console_getline(buffer, INPUT_BUFFER);
        commands_execute(buffer);
    }
}
