#include "driver_vera_sd.h"
#include "../../src/drivers/driver_vera_sd_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
/* Scripted byte framing, independent of the emulator card implementation.
 * Native payload kernels have their own timeout return; this exercises portable
 * framing and C payload fallback, especially a timeout after an accepted write. */
typedef struct { unsigned transfers, fail_at; unsigned char writing; } spi;
static void write_reg(void *context,unsigned char reg,unsigned char value)
{
    spi *s=context; (void)value;
    if(reg==0x1E) ++s->transfers;
}
static unsigned char read_reg(void *context,unsigned char reg)
{
    spi *s=context; unsigned at=s->transfers-1;
    if(reg==0x1F) return s->transfers && at==s->fail_at ? 0x80 : 0;
    if(at==7) return 0; /* Command response. */
    if(s->writing) return at==523 ? 5 : 0xFF;
    if(at==8) return 0xFE;
    return at>=9 && at<521 ? (unsigned char)(at-9) : 0xFF;
}
static void setup(vera_sd_driver_t *d,spi *s,unsigned fail,unsigned char writing)
{
    memset(s,0,sizeof *s); s->fail_at=fail; s->writing=writing;
    vera_sd_driver_init(d,s,write_reg,read_reg);
    d->initialized=1; d->high_capacity=1;
}
int main(void)
{
    vera_sd_driver_t d; spi s; unsigned char buffer[512]; unsigned i;
    setup(&d,&s,~0u,0);
    CHECK(vera_sd_read_block(&d,1,buffer)==SD_SPI_OK);
    for(i=0;i<512;++i) CHECK(buffer[i]==(unsigned char)i);
    setup(&d,&s,~0u,1);
    CHECK(vera_sd_write_block(&d,1,buffer)==SD_SPI_OK);
    setup(&d,&s,524,1);
    CHECK(vera_sd_write_block(&d,1,buffer)==SD_SPI_ERR_TIMEOUT);
    setup(&d,&s,521,0);
    CHECK(vera_sd_read_block(&d,1,buffer)==SD_SPI_ERR_TIMEOUT);
    setup(&d,&s,9,0);
    CHECK(vera_sd_read_block(&d,1,buffer)==SD_SPI_ERR_TIMEOUT);
    setup(&d,&s,0,0);
    CHECK(!vera_sd_wait_ready(&d,1) && d.last_status==SD_SPI_ERR_TIMEOUT);
    /* A fresh operation can recover after a transient controller timeout. */
    s.fail_at=~0u; s.transfers=0;
    CHECK(vera_sd_read_block(&d,1,buffer)==SD_SPI_OK);
    puts("PASS: SD framing, payload/CRC/write-busy timeouts and next-operation recovery");
    return 0;
}
