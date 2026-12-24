/* The real portable guest driver talks to the production VERA/SPI/card model.
 * Temporary synthetic cards only; no physical card or base image is written. */
#include "jre8emu/vera.h"
#include "jre8emu/hash.h"
#include "driver_vera_sd.h"
#include "../../src/drivers/driver_vera_sd_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x);exit(1); } } while(0)
typedef struct { emu_vera v; bool slow,automatic; } bridge;
static void tick(bridge *b) { CHECK(emu_vera_advance(&b->v,b->v.now+1000)==EMU_OK); }
static void write_reg(void *context,unsigned char reg,unsigned char value) {
    bridge *b=context; tick(b);
    if(reg==31) {
        CHECK(!(value&0xf8));
        if(value&2) b->slow=true;
        if(value&4) b->automatic=true;
    }
    CHECK(emu_vera_access(&b->v,reg,EMU_WRITE,&value)==EMU_OK);
}
static unsigned char read_reg(void *context,unsigned char reg) {
    bridge *b=context; uint8_t value; tick(b);
    CHECK(emu_vera_access(&b->v,reg,EMU_READ,&value)==EMU_OK); return value;
}
static void wait_idle(bridge *b) {
    unsigned left=65535;
    while(read_reg(b,31)&128) CHECK(--left);
}
static uint8_t pattern(unsigned sector,unsigned offset) { return (uint8_t)((sector*13+offset*17)^(offset>>3)); }
static void test_card(bool sdsc) {
    const char *path=sdsc?"sd-bridge-sdsc.img":"sd-bridge-sdhc.img";
    uint8_t data[512],expected[512],before[32],after[32];
    FILE *file=fopen(path,"wbx"); CHECK(file);
    for(unsigned sector=0;sector<16;++sector) {
        for(unsigned i=0;i<512;++i) data[i]=pattern(sector,i);
        CHECK(fwrite(data,1,512,file)==512);
    }
    CHECK(!fclose(file));
    bridge *b=calloc(1,sizeof *b); CHECK(b); emu_vera_init(&b->v);
    CHECK(emu_sd_open(&b->v.card,path)==EMU_OK); b->v.card.sdsc=sdsc;
    CHECK(emu_sha256_file(b->v.card.image,before)==EMU_OK);
    vera_sd_driver_t driver;
    vera_sd_driver_init(&driver,b,write_reg,read_reg);
    sd_spi_status_t initialized=vera_sd_init_card(&driver);
    if(sdsc) {
        /* The existing guest policy rejects SDv2 OCR without CCS. The card
         * model supports that profile, so test its established byte-addressed
         * framing separately rather than silently changing guest policy. */
        CHECK(initialized==SD_SPI_ERR_R1);
        vera_sd_reset(&driver); driver.initialized=1; driver.high_capacity=0;
    } else CHECK(initialized==SD_SPI_OK && driver.high_capacity);
    CHECK(b->slow && !driver.ctrl_shadow && !b->v.spi_ctrl);
    CHECK(vera_sd_read_block(&driver,3,data)==SD_SPI_OK);
    for(unsigned i=0;i<512;++i) CHECK(data[i]==pattern(3,i));
    /* Prime a normal CMD17, then read a complete payload using actual Auto-TX
     * DATA reads. The initial DATA read returns the token and clocks byte 0. */
    CHECK(vera_sd_select(&driver));
    CHECK(vera_sd_cmd(&driver,17,sdsc?4*512:4,1)==0);
    uint8_t token=255; unsigned remaining=32;
    while(token==255 && remaining--) token=vera_sd_transfer(&driver,255);
    CHECK(token==254);
    vera_sd_set_autotx(&driver,1);
    CHECK((b->v.spi_ctrl&5)==5 && b->automatic);
    CHECK(read_reg(b,30)==254); wait_idle(b);
    for(unsigned i=0;i<512;++i) { data[i]=read_reg(b,30); wait_idle(b); CHECK(data[i]==pattern(4,i)); }
    vera_sd_set_autotx(&driver,0);
    CHECK(!(b->v.spi_ctrl&4));
    (void)read_reg(b,30); /* First CRC byte fetched by the last DATA read. */
    (void)vera_sd_transfer(&driver,255); /* Second CRC byte. */
    vera_sd_deselect(&driver);
    for(unsigned i=0;i<512;++i) expected[i]=(uint8_t)(i^0x5a);
    CHECK(vera_sd_write_block(&driver,5,expected)==SD_SPI_OK);
    CHECK(vera_sd_read_block(&driver,5,data)==SD_SPI_OK && !memcmp(data,expected,512));
    CHECK(!b->v.spi_ctrl && !b->v.card.selected && !b->v.spi_busy);
    CHECK(emu_sha256_file(b->v.card.image,after)==EMU_OK && !memcmp(before,after,32));
    emu_sd_close(&b->v.card); free(b); CHECK(!remove(path));
    printf("PASS: %s slow mask, explicit/Auto-TX reads, overlay write/read and unchanged base\n",sdsc?"established SDSC (SDv2 initialization rejected by policy)":"SDHC initialization");
}
int main(void) { test_card(false); test_card(true); return 0; }
