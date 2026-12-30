/* VERA L1 text over L0 bitmap. A single 8x8 glyph selects the two ink
 * nibbles, four rows each. Transparent ink exposes the original bitmap
 * for the HUD, weapon and both halves of any actor-bearing ray. */
static unsigned char tile_mode,tile_pair,layer1[7];
#ifdef RC_BENCH2
static unsigned int fixed_fields[2],turn_frames[2];
#endif
static void tile_capture(void) {
    unsigned char i;
    for(i=0;i<7;++i) layer1[i]=app_platform_vera_read_reg(20+i);
}
static void tile_restore(void) {
    unsigned char i;
    app_platform_vera_write_reg(9,0x51);
    for(i=0;i<7;++i) app_platform_vera_write_reg(20+i,layer1[i]);
}
static void tile_setup(void) {
    unsigned int n;
    app_platform_vera_write_reg(9,0x51);
    if(!tile_mode) return;
    /* 64x32 map and font in the app asset region. Leave margins transparent. */
    app_platform_vera_write_address(0x4000,0x10);
    for(n=0;n<4096;++n) app_platform_vera_write_reg(3,0);
    app_platform_vera_write_address(0x5000,0x10);
    for(n=0;n<8;++n) app_platform_vera_write_reg(3,n<4?255:0);
    for(n=20;n<27;++n) app_platform_vera_write_reg((unsigned char)n,0);
    app_platform_vera_write_reg(20,0x10);
    app_platform_vera_write_reg(21,0x20);
    app_platform_vera_write_reg(22,0x28);
    app_platform_vera_write_reg(9,0x71);
}
/* The leaf packs two sampled, solid-colour rows in each attribute.
 * NULL clears the overlay for the bitmap actor/weapon stripe. */
#ifdef _Z80
void rc_tile_attributes(const unsigned char*) __z88dk_fastcall;
#else
void rc_tile_attributes(const unsigned char*);
#endif
static void tile_column(unsigned char col) {
    /* Each even/odd column uses the same 40-mode ray. VERA stride 128
     * advances one 64-cell map row per attribute write. */
    app_platform_vera_write_address(0x4201u+col,0x80);
    rc_tile_attributes(tile_pair?column_pixels:0);
}
