#include "app_common.h"
#include "app_vera_probe.h"
#include "app_crc32.h"

static app_vera_probe sample;
static unsigned char crc[4];
static void byte(unsigned char value) {
    app_putc(' '); app_put_hex8(value);
    crc[0]^=value; step_nibble(crc); step_nibble(crc);
}
static void newline(void) { app_putc('\n'); }
void transient_main(void) {
    char args[APP_INPUT_BUFFER]; char* argv[APP_MAX_ARGS];
    unsigned char status,page,i,port,direction,step;
    if(app_get_args(args,argv,APP_MAX_ARGS)!=1) { app_puts("Usage: VERACOMP (idle shell; JP1 OPEN)\n"); app_exit(1); return; }
    status=app_vera_probe_capture(&sample);
    if(status!=1) {
        app_puts(status?"VERACOMP: SPI selected; no changes made.\n":"VERACOMP: SPI busy; no changes made.\n");
        app_exit(1); return;
    }
    for(i=0;i<4;++i) crc[i]=255;
    app_puts("VERACOMP1 BEGIN\nMETA"); byte(sample.ctrl_before); byte(sample.spi_before); byte(sample.increments); newline();
    for(port=0;port<2;++port) {
        app_puts("ADDR"); byte(port);
        for(i=0;i<3;++i) byte(sample.addr_before[port][i]); newline();
    }
    for(page=0;page<APP_VERA_PROBE_PAGES;++page) {
        app_puts("BANK"); byte(page); byte(sample.bank_ctrl[page]);
        for(i=0;i<4;++i) byte(sample.bank_data[page][i]); newline();
    }
    for(port=0;port<2;++port) {
        for(i=0;i<APP_VERA_PROBE_HIGH;++i) {
            app_puts("HIGH"); byte(port); byte(app_vera_probe_high_values[i]); byte(sample.high[port][i]); newline();
        }
        for(direction=0;direction<2;++direction) for(step=0;step<16;++step) {
            app_puts("INC"); byte(port); byte(direction); byte(step);
            for(i=0;i<3;++i) byte(sample.increment[port][direction][step][i]); newline();
        }
    }
    for(i=0;i<APP_VERA_PROBE_SPI;++i) {
        app_puts("SPI"); byte(app_vera_probe_spi_values[i]); byte(sample.spi[i]); newline();
    }
    app_puts("RESTORE"); byte(sample.ctrl_after); byte(sample.spi_after);
    for(port=0;port<2;++port) for(i=0;i<3;++i) byte(sample.addr_after[port][i]); newline();
    app_puts("VERACOMP1 END ");
    for(i=4;i;--i) app_put_hex8((unsigned char)(crc[i-1]^255)); newline();
    app_exit(0);
}
