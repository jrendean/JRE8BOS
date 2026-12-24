#ifndef APP_VERA_PROBE_H
#define APP_VERA_PROBE_H

/* A bounded compatibility observation, not a hardware accuracy claim. No
 * DATA writes, IRQ acknowledgements, audio writes or flash commands occur.
 * Run from an idle shell with JP1 open. Capture completes and restores the
 * sampled control/address/SPI registers before any console output. */
#define APP_VERA_PROBE_PAGES 64
#define APP_VERA_PROBE_HIGH 9
#define APP_VERA_PROBE_SPI 8
typedef struct {
    unsigned char ctrl_before,ctrl_after,spi_before,spi_after,increments;
    unsigned char addr_before[2][3],addr_after[2][3];
    unsigned char bank_ctrl[APP_VERA_PROBE_PAGES];
    unsigned char bank_data[APP_VERA_PROBE_PAGES][4];
    unsigned char high[2][APP_VERA_PROBE_HIGH];
    unsigned char increment[2][2][16][3];
    unsigned char spi[APP_VERA_PROBE_SPI];
} app_vera_probe;
extern const unsigned char app_vera_probe_high_values[APP_VERA_PROBE_HIGH];
extern const unsigned char app_vera_probe_spi_values[APP_VERA_PROBE_SPI];
/* 1: captured; 0: SPI busy timeout; 2: SPI already selected. Failures issue
 * no writes. A nonzero active FX address mode skips DATA-read increments. */
unsigned char app_vera_probe_capture(app_vera_probe* result);
#endif
