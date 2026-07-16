#include "console.h"
#include "commands.h"
#include "bios.h"

#define INPUT_BUFFER 64

#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif

int main(void) {
    console_init();
    console_puts("\033[2J\033[HJRE8BOS (" SYSTEM_NAME ")\r\n");
    console_puts("UART\n");

    bios_led_init();
    bios_spi_init();
    bios_lcd_init();

    if (console_autodetect_output()) {
        console_puts("VERA ok\n");
    } else {
        console_puts("VERA none\n");
    }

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
