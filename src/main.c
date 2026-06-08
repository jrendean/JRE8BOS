#include "console.h"
#include "hal.h"

int main(void) {
    console_init();
    platform_led_init();
    lcd_init();

    console_run();
    return 0;
}
