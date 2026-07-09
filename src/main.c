#include "console.h"
#include "commands.h"
#include "bios.h"

#define INPUT_BUFFER 64
#define ENABLE_LCD_INIT 1
#define ENABLE_AUTOBOOT 1

#if defined(_Z80)
#define SYSTEM_NAME "Z80"
#elif defined(_6502)
#define SYSTEM_NAME "6502"
#else
#define SYSTEM_NAME "unknown"
#endif

int main(void) {
    console_init();
    bios_led_init();
    bios_spi_init();
#if ENABLE_LCD_INIT
    bios_lcd_init();
#endif
    bios_vera_init();
    bios_vera_puts("JRE8BOS (" SYSTEM_NAME ")\n");

#if ENABLE_AUTOBOOT
    console_puts("\033[2J\033[HJRE8BOS (" SYSTEM_NAME ") Ready\r\n");
    (void)commands_boot_system();
#endif
    console_run();
    return 0;
}

void console_run(void) {
    char buffer[INPUT_BUFFER];

#if !ENABLE_AUTOBOOT
    console_puts("\033[2J\033[HJRE8BOS (" SYSTEM_NAME ") Ready\r\n");
#endif
    //console_puts("JRE8BOS Ready\r\n");
    while (1) {
        console_puts("> ");
        console_getline(buffer, INPUT_BUFFER);
        commands_execute(buffer);
    }
}
