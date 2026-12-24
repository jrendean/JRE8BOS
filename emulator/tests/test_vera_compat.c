/* Execute the shared C observer through the production rev4 device, then an
 * independent banked-register fixture. The latter is not an R48 emulator. */
#include "jre8emu/vera.h"
#include "../../src/apps/diag/app_vera_probe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while(0)
static emu_vera *device;
static bool banked,forced_busy;
static unsigned writes;
static uint8_t mock_ctrl,mock_spi,mock_addr[2][3];
static uint8_t mock_page[64][4];
static uint32_t step_value(unsigned index) {
    if(!index) return 0;
    if(index<=10) return UINT32_C(1)<<(index-1);
    return UINT32_C(40)<<(index-11);
}
static void advance(void) { CHECK(emu_vera_advance(device,device->now+200)==EMU_OK); }
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    uint8_t value;
    if(forced_busy && reg==31) return 128;
    if(banked) {
        unsigned port=mock_ctrl&1;
        if(reg<=2) return mock_addr[port][reg];
        if(reg==5) return mock_ctrl;
        if(reg==31) return mock_spi;
        if(reg>=9 && reg<=12) return mock_page[mock_ctrl>>1][reg-9];
        CHECK(reg==3 || reg==4);
        port=reg-3;
        uint32_t address=mock_addr[port][0]+256u*mock_addr[port][1]+65536u*(mock_addr[port][2]&1);
        uint32_t delta=step_value(mock_addr[port][2]>>4);
        address=(address+((mock_addr[port][2]&8)?0x20000-delta:delta))&0x1ffff;
        mock_addr[port][0]=(uint8_t)address; mock_addr[port][1]=(uint8_t)(address>>8);
        mock_addr[port][2]=(mock_addr[port][2]&254)|(uint8_t)(address>>16);
        return 0xa5;
    }
    advance(); CHECK(emu_vera_access(device,reg,EMU_READ,&value)==EMU_OK); return value;
}
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    CHECK(reg<=2 || reg==5 || reg==31); ++writes;
    if(reg==5) CHECK(!(value&128));
    if(reg==31) CHECK(!(value&1));
    if(banked) {
        if(reg<=2) mock_addr[mock_ctrl&1][reg]=value;
        if(reg==5) mock_ctrl=value&127;
        if(reg==31) mock_spi=value&6;
    } else { advance(); CHECK(emu_vera_access(device,reg,EMU_WRITE,&value)==EMU_OK); }
}
static void check_increment(const app_vera_probe *sample) {
    CHECK(sample->increments);
    for(unsigned port=0;port<2;++port) for(unsigned direction=0;direction<2;++direction) for(unsigned n=0;n<16;++n) {
        uint32_t delta=step_value(n),start=direction?16:0x1fff0;
        uint32_t expected=(start+(direction?0x20000-delta:delta))&0x1ffff;
        const uint8_t *p=sample->increment[port][direction][n];
        CHECK(p[0]==(expected&255) && p[1]==((expected>>8)&255));
        CHECK(p[2]==((n<<4)|(direction?8:0)|(expected>>16)));
    }
}
static void fixture(bool extended,bool active_fx) {
    app_vera_probe sample; unsigned initial_writes;
    const uint8_t address[2][3]={{0xe1,0x97,0x59},{0xff,0x12,0x88}};
    banked=extended; forced_busy=false; writes=0;
    emu_vera_init(device);
    if(extended) {
        mock_ctrl=3; mock_spi=6; memcpy(mock_addr,address,sizeof address);
        for(unsigned page=0;page<64;++page) for(unsigned i=0;i<4;++i) mock_page[page][i]=(uint8_t)(page*4+i);
        mock_page[2][0]=active_fx?1:0;
        const uint8_t version[]={0x56,48,156,1}; memcpy(mock_page[63],version,4);
    } else {
        device->ctrl=3; device->spi_ctrl=6;
        for(unsigned port=0;port<2;++port) {
            device->address[port]=address[port][0]+256u*address[port][1]+65536u*(address[port][2]&1);
            device->address_high[port]=address[port][2]&0xf9;
        }
    }
    CHECK(app_vera_probe_capture(&sample)==1);
    CHECK(sample.ctrl_before==3 && sample.ctrl_after==3 && sample.spi_before==6 && sample.spi_after==6);
    CHECK(!memcmp(sample.addr_before,address,sizeof address) && !memcmp(sample.addr_after,address,sizeof address));
    for(unsigned page=0;page<64;++page) {
        CHECK(sample.bank_ctrl[page]==(extended?(page*2+1):((page&1)*2+1)));
        for(unsigned i=0;i<4;++i) CHECK(sample.bank_data[page][i]==(extended?mock_page[page][i]:device->composer[page&1][i]));
    }
    for(unsigned port=0;port<2;++port) for(unsigned i=0;i<APP_VERA_PROBE_HIGH;++i)
        CHECK(sample.high[port][i]==(app_vera_probe_high_values[i]&(extended?255:249)));
    for(unsigned i=0;i<APP_VERA_PROBE_SPI;++i) CHECK(sample.spi[i]==(app_vera_probe_spi_values[i]&6));
    if(!active_fx) check_increment(&sample);
    else {
        CHECK(!sample.increments);
        for(unsigned i=0;i<sizeof sample.increment;++i) CHECK(((const uint8_t*)sample.increment)[i]==0);
    }
    CHECK(!device->card.reads && !device->card.writes && !device->card.selected);
    initial_writes=writes; forced_busy=true;
    CHECK(app_vera_probe_capture(&sample)==0 && writes==initial_writes);
    forced_busy=false;
    if(extended) mock_spi=1; else device->spi_ctrl=1;
    CHECK(app_vera_probe_capture(&sample)==2 && writes==initial_writes);
    printf("PASS: %s%s observation, exact restoration, address wrap, read-only SPI and failure guards\n",extended?"synthetic banked":"production rev4",active_fx?" with active FX":"");
}
int main(void) {
    device=malloc(sizeof *device); CHECK(device);
    fixture(false,false); fixture(true,false); fixture(true,true);
    free(device); return 0;
}
