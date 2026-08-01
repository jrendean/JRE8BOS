#ifndef DRIVER_SNES_CONTROLLER_H
#define DRIVER_SNES_CONTROLLER_H

#define SNES_BUTTON_B      0x0001
#define SNES_BUTTON_Y      0x0002
#define SNES_BUTTON_SELECT 0x0004
#define SNES_BUTTON_START  0x0008
#define SNES_BUTTON_UP     0x0010
#define SNES_BUTTON_DOWN   0x0020
#define SNES_BUTTON_LEFT   0x0040
#define SNES_BUTTON_RIGHT  0x0080
#define SNES_BUTTON_A      0x0100
#define SNES_BUTTON_X      0x0200
#define SNES_BUTTON_L      0x0400
#define SNES_BUTTON_R      0x0800

typedef void (*snes_controller_set_line_fn)(void* context, unsigned char high);
typedef unsigned char (*snes_controller_read_data_fn)(void* context);
typedef void (*snes_controller_delay_fn)(void* context);

typedef struct {
    void* context;
    snes_controller_set_line_fn set_latch;
    snes_controller_set_line_fn set_clock;
    snes_controller_read_data_fn read_data;
    snes_controller_delay_fn delay;
} snes_controller_driver_t;

void snes_controller_init(snes_controller_driver_t* driver);
unsigned int snes_controller_read_buttons(snes_controller_driver_t* driver);

#endif
