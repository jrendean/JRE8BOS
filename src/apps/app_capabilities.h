#ifndef APP_CAPABILITIES_H
#define APP_CAPABILITIES_H

#define APP_CAP_VERA  0x01
#define APP_CAP_INPUT 0x02
#define APP_CAP_BANKS 0x04
#define APP_CAP_LCD   0x08
#define APP_CAP_LEDS  0x10
#define APP_CAP_PSG   0x20
#define APP_CAP_FRAME_POLL 0x40

typedef struct {
    unsigned char declared; /* Board wiring contract, never an attached-device probe. */
    unsigned char led_count, lcd_columns, lcd_rows, snes_ports;
    unsigned char vera_major; /* 0 means unknown; must not imply FX support. */
} app_capabilities_t;

/* Unknown LCD geometry/revision stays zero. A product may supply its own
 * descriptor to the same consumers for absent devices or different wiring. */
const app_capabilities_t* app_capabilities_default(void);

#endif
