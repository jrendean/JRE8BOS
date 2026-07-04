#include "console.h"
#include "commands.h"
#include "platform.h"

#define INPUT_BUFFER 64
#define ENABLE_LCD_INIT 1

int main(void) {
    console_init();
    platform_led_init();
    platform_spi_init();
#if ENABLE_LCD_INIT
    lcd_init();
#endif
    vera_init();
    vera_printstring("JRE8BOS\n");

    console_run();
    return 0;
}

void console_run(void) {
    char buffer[INPUT_BUFFER];

    console_puts("\033[2J\033[HJRE8BOS Ready\r\n");
    //console_puts("JRE8BOS Ready\r\n");
    while (1) {
        console_puts("> ");
        console_getline(buffer, INPUT_BUFFER);
        commands_execute(buffer);
    }
}
