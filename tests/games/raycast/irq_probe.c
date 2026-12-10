#include "app_platform_vera.h"
volatile unsigned char native_finished;
unsigned char native_irq_readings[6];
void transient_main(void) {
    native_irq_readings[0]=app_platform_vera_read_irq();
    app_platform_vera_write_irq(0);
    native_irq_readings[1]=app_platform_vera_read_irq();
    app_platform_vera_write_irq(2);
    native_irq_readings[2]=app_platform_vera_read_irq();
    app_platform_vera_write_irq(1);
    native_irq_readings[3]=app_platform_vera_read_irq();
    app_platform_vera_write_irq(4);
    native_irq_readings[4]=app_platform_vera_read_irq();
    app_platform_vera_write_irq(255);
    native_irq_readings[5]=app_platform_vera_read_irq();
    native_finished=1;
    for(;;) {}
}
