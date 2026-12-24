/* Bounded idle-shell R48 compatibility workload. Only 64 scratch VRAM bytes
 * at $1F000 are modified and restored. FX cache/math are left disabled/clear.
 * No SPI, flash, display, interrupt or audio register is written. */
#include "app_common.h"
#include "app_platform_vera.h"
static unsigned char saved[64],address_before[2][3],result[29];
static unsigned char ctrl_before;
static unsigned char read_steps[2];
static void wr(unsigned char reg,unsigned char value) { app_platform_vera_write_reg(reg,value); }
static unsigned char rd(unsigned char reg) { return app_platform_vera_read_reg(reg); }
static void page(unsigned char bank) { wr(5,(unsigned char)(bank<<1)); }
static void location(unsigned char offset,unsigned char flags) {
    page(0);wr(0,offset);wr(1,0xf0);wr(2,(unsigned char)(1|flags));
}
static void control(unsigned char value) { page(2);wr(9,value);page(0); }
static void cache(unsigned char a,unsigned char b,unsigned char c,unsigned char d) {
    page(6);wr(9,a);wr(10,b);wr(11,c);wr(12,d);page(0);
}
static void read_result(unsigned char offset,unsigned char start,unsigned char count) {
    unsigned char i;control(0);
    for(i=0;i<count;++i) { location((unsigned char)(offset+i),0);result[(unsigned char)(start+i)]=rd(3); }
}
void transient_main(void) {
    char args[APP_INPUT_BUFFER];char* argv[APP_MAX_ARGS];
    unsigned char i,p,original_fx,version[3];
#ifndef VERAFX_RAM_ENTRY
    if(app_get_args(args,argv,APP_MAX_ARGS)!=1) { app_puts("Usage: VERAFX (idle shell; JP1 OPEN)\n");app_exit(1);return; }
#else
    (void)args;(void)argv;
#endif
    ctrl_before=rd(5);page(63);for(i=0;i<3;++i) version[i]=rd((unsigned char)(10+i));
    page(2);original_fx=rd(9);wr(5,ctrl_before);
    if(version[0]!=48 || original_fx) {
        app_puts("VERAFX: R48 with idle FX_CTRL=0 required; no VRAM changed.\n");app_exit(1);return;
    }
    for(p=0;p<2;++p) { wr(5,p);for(i=0;i<3;++i) address_before[p][i]=rd(i); }
    for(i=0;i<64;++i) { location(i,0);saved[i]=rd(3); }
    for(p=0;p<2;++p) {
        wr(5,p);wr(0,0);wr(1,0xf0);wr(2,17);(void)rd((unsigned char)(3+p));read_steps[p]=rd(0);
    }
    location(0,16);for(i=0;i<64;++i) wr(3,0xee);
    cache(0x12,0x34,0x56,0x78);control(64);location(0,0);wr(3,0);read_result(0,0,4);
    cache(0x12,0x34,0x56,0x78);control(64);location(5,0);wr(3,0x55);read_result(4,4,4);
    cache(0,0x20,0,4);control(192);location(8,0);wr(3,255);read_result(8,8,4);
    control(4);location(12,4);wr(3,0xab);wr(3,0xb7);read_result(12,12,1);
    cache(0xfe,255,3,0);page(2);wr(12,0x90);control(64);location(16,0);wr(3,0);read_result(16,13,4);
    page(6);(void)rd(10);control(64);location(20,0);wr(3,0);read_result(20,17,4);
    page(6);(void)rd(9);control(64);location(24,0);wr(3,0);read_result(24,21,4);
    control(0);location(32,16);for(i=0;i<4;++i) wr(3,(unsigned char)(0xa1+i));
    page(2);wr(12,128);control(32);location(32,16);for(i=0;i<4;++i) (void)rd(3);
    control(64);location(36,0);wr(3,0);read_result(36,25,4);
    control(0);page(2);wr(12,128);cache(0,0,0,0);
    location(0,16);for(i=0;i<64;++i) wr(3,saved[i]);
    for(i=0;i<64;++i) { location(i,0);if(rd(3)!=saved[i]) break; }
    p=(unsigned char)(i==64);
    for(i=0;i<2;++i) { unsigned char j;wr(5,i);for(j=0;j<3;++j) wr(j,address_before[i][j]); }
    wr(5,ctrl_before);
    app_puts("VERAFX2 ");for(i=0;i<3;++i) { app_put_hex8(version[i]);app_putc(' '); }
    for(i=0;i<29;++i) { app_put_hex8(result[i]);app_putc(' '); }
    app_puts("READ ");app_put_hex8(read_steps[0]);app_putc(' ');app_put_hex8(read_steps[1]);app_putc(' ');
    app_puts(p?"RESTORED\n":"RESTORE-FAILED\n");app_exit(p?0:1);
}
