#include "i2c.h"
#include <assert.h>
#include <stdio.h>
#ifdef I2C_Z80_TEST
volatile unsigned int i2c_test_failure;
volatile unsigned char i2c_test_finished;
void i2c_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { i2c_test_failure=__LINE__; i2c_test_stop(); } } while(0)
#endif
static unsigned int remaining, stretch, reads;
static unsigned char bit, stuck;
static void unused(void* context) { (void)context; }
static void release_clock(void* context) { (void)context; remaining=stretch; }
static unsigned char clock_high(void* context) {
    (void)context; ++reads;
    if(stuck) return 0;
    if(remaining) { --remaining; return 0; }
    return 1;
}
static unsigned char data_high(void* context) {
    (void)context;
    assert(bit<8); return (unsigned char)((0xA5U>>(7-bit++))&1);
}
static void run(void) {
    i2c_bus_t bus; unsigned char value;
    bus.context=0; bus.scl_drive_low=unused; bus.scl_release=release_clock;
    bus.sda_drive_low=unused; bus.sda_release=unused;
    bus.scl_read=clock_high; bus.sda_read=data_high; bus.delay=unused;
    bit=0; stretch=0;
    assert(i2c_read_byte(&bus,&value,0)==I2C_OK && value==0xA5 && bit==8);
    bit=0; stretch=2;
    assert(i2c_read_byte(&bus,&value,1)==I2C_OK && value==0xA5 && bit==8);
    bit=0; reads=0; stuck=1;
    assert(i2c_read_byte(&bus,&value,0)==I2C_ERR_TIMEOUT && !bit && reads<=256);
}
#ifdef I2C_Z80_TEST
void system_main(void) { run(); i2c_test_finished=1; i2c_test_stop(); }
#else
int main(void) { run(); puts("PASS: I2C read bits, clock stretching and bounded timeout"); return 0; }
#endif
