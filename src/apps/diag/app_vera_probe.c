/* Independent register/address observation through the existing C transport.
 * Behavioral references: docs/hardware/VERA_COMPATIBILITY.md. */
#include "app_vera_probe.h"
#include "app_platform_vera.h"

const unsigned char app_vera_probe_high_values[APP_VERA_PROBE_HIGH]={0,2,4,8,16,32,64,128,255};
const unsigned char app_vera_probe_spi_values[APP_VERA_PROBE_SPI]={0,2,4,6,16,32,48,54};

static void read_address(unsigned char* out) {
    unsigned char i;
    for(i=0;i<3;++i) out[i]=app_platform_vera_read_reg(i);
}
static void write_address(const unsigned char* in) {
    unsigned char i;
    for(i=0;i<3;++i) app_platform_vera_write_reg(i,in[i]);
}
unsigned char app_vera_probe_capture(app_vera_probe* out) {
    unsigned int left=65535u;
    unsigned char value,port,page,i,direction,step;
    do {
        value=app_platform_vera_read_reg(31);
        if(!(value&128)) break;
    } while(--left);
    if(!left) return 0;
    if(value&1) return 2;
    out->spi_before=value;
    out->ctrl_before=app_platform_vera_read_reg(5);
    for(port=0;port<2;++port) {
        app_platform_vera_write_reg(5,(unsigned char)((out->ctrl_before&126)|port));
        read_address(out->addr_before[port]);
    }
    for(page=0;page<APP_VERA_PROBE_PAGES;++page) {
        app_platform_vera_write_reg(5,(unsigned char)((page<<1)|(out->ctrl_before&1)));
        out->bank_ctrl[page]=app_platform_vera_read_reg(5);
        for(i=0;i<4;++i) out->bank_data[page][i]=app_platform_vera_read_reg((unsigned char)(9+i));
    }
    /* Do not change an active FX mode to obtain a tidier observation. The
     * legacy controller has no extended DCSEL; otherwise inspect FX_CTRL. */
    out->increments=(unsigned char)(!(out->bank_ctrl[2]&124) || !(out->bank_data[2][0]&3));
    for(port=0;port<2;++port) {
        app_platform_vera_write_reg(5,port);
        for(i=0;i<APP_VERA_PROBE_HIGH;++i) {
            app_platform_vera_write_reg(2,app_vera_probe_high_values[i]);
            out->high[port][i]=app_platform_vera_read_reg(2);
        }
        if(out->increments) {
            for(direction=0;direction<2;++direction) for(step=0;step<16;++step) {
                /* Cross the 17-bit boundary in each direction. No VRAM is
                 * written: DATA reads observe arbitrary existing bytes. */
                app_platform_vera_write_reg(0,(unsigned char)(direction?16:240));
                app_platform_vera_write_reg(1,(unsigned char)(direction?0:255));
                app_platform_vera_write_reg(2,(unsigned char)((step<<4)|(direction?8:1)));
                (void)app_platform_vera_read_reg((unsigned char)(3+port));
                read_address(out->increment[port][direction][step]);
            }
        } else {
            for(direction=0;direction<2;++direction) for(step=0;step<16;++step)
                for(i=0;i<3;++i) out->increment[port][direction][step][i]=0;
        }
    }
    for(i=0;i<APP_VERA_PROBE_SPI;++i) {
        app_platform_vera_write_reg(31,app_vera_probe_spi_values[i]);
        out->spi[i]=app_platform_vera_read_reg(31);
    }
    app_platform_vera_write_reg(31,out->spi_before);
    for(port=0;port<2;++port) {
        app_platform_vera_write_reg(5,(unsigned char)((out->ctrl_before&126)|port));
        write_address(out->addr_before[port]); read_address(out->addr_after[port]);
    }
    app_platform_vera_write_reg(5,out->ctrl_before);
    out->ctrl_after=app_platform_vera_read_reg(5);
    out->spi_after=app_platform_vera_read_reg(31);
    return 1;
}
