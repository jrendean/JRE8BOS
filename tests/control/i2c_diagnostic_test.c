/* A failed read may still have filled its output. The diagnostic must retain
 * status failure and report a failed restore, rather than comparing bytes alone. */
#include <assert.h>
#include <stdio.h>
#include "../../src/apps/utils/i2cdiag.c"
#ifdef I2C_DIAGNOSTIC_Z80_TEST
volatile unsigned int i2c_diagnostic_failure;
volatile unsigned char i2c_diagnostic_finished;
void i2c_diagnostic_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { i2c_diagnostic_failure=__LINE__;i2c_diagnostic_stop(); } } while(0)
#endif
static unsigned char mode,index,read_count,restored;
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* s) { (void)s; }
void bdos_exit(unsigned char code) { (void)code; }
void bdos_exit_success(void) {}
void app_platform_i2c_init(i2c_bus_t* bus) { (void)bus; }
static void unchanged(void* context) { (void)context; }
static unsigned char high(void* context) { (void)context;return 1; }
i2c_status_t i2c_start(i2c_bus_t* bus) { (void)bus;index=0;return I2C_OK; }
i2c_status_t i2c_restart(i2c_bus_t* bus) { return i2c_start(bus); }
i2c_status_t i2c_stop(i2c_bus_t* bus) { (void)bus;return I2C_OK; }
i2c_status_t i2c_write_byte(i2c_bus_t* bus,unsigned char value) {
    (void)bus;
    if(!index++) return value==0xDE || value==0xDF?I2C_OK:I2C_ERR_NACK;
    if(index==3 && value==0x5A) { ++restored;if(mode==3) return I2C_ERR_NACK; }
    return I2C_OK;
}
i2c_status_t i2c_read_byte(i2c_bus_t* bus,unsigned char* value,unsigned char ack) {
    (void)bus;(void)ack;++read_count;*value=read_count==1?0x5A:0xA5;
    return (mode==1 && read_count==2) || (mode==2 && read_count==3)?I2C_ERR_TIMEOUT:I2C_OK;
}
static void ignored_byte(unsigned char n) { (void)n; }
static void run(void) {
    i2c_bus_t bus;
    bus.context=0;bus.scl_drive_low=unchanged;bus.scl_release=unchanged;
    bus.sda_drive_low=unchanged;bus.sda_release=unchanged;bus.delay=unchanged;
    bus.scl_read=high;bus.sda_read=high;os->console_put_hex8=ignored_byte;
    for(mode=0;mode<4;++mode) {
        read_count=restored=0;
        assert(run_diagnostic(&bus)==(mode==0));
        assert(read_count==3 && restored==1);
    }
}
#ifdef I2C_DIAGNOSTIC_Z80_TEST
void system_main(void) { run();i2c_diagnostic_finished=1;i2c_diagnostic_stop(); }
#else
int main(void) { run();puts("PASS: I2C diagnostic preserves read and SRAM-restore failures");return 0; }
#endif
