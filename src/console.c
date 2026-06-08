#include "console.h"
#include "commands.h"
#include "hal.h"

#define INPUT_BUFFER 64

void console_init(void) {
    terminal_init();
}

void console_putc(char c) {
    if (c == '\n') {
        terminal_putc('\r');
    }
    terminal_putc(c);
}

void console_puts(const char* s) {
    while (*s) {
        console_putc(*s++);
    }
}

void console_getline(char* buffer, int maxlen) {
    int i = 0;

    while (i < maxlen - 1) {
        char c = terminal_getc();

        if (c == '\r' || c == '\n') {
            console_putc('\n');
            break;
        }
       
        if (c == 8 || c == 127) { // backspace
            if (i > 0) {
                i--;
                console_puts("\b \b");
            }
            continue;
        }

        buffer[i++] = c;
        console_putc(c); // echo
    }

    buffer[i] = '\0';
}

void console_run(void) {
    char buffer[INPUT_BUFFER];

    console_puts("\033[2J\033[HJRE8BOS Ready\r\n");
    while (1) {
        console_puts("> ");
        console_getline(buffer, INPUT_BUFFER);
        commands_execute(buffer);
    }
}
