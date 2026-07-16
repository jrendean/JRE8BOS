#ifndef DRIVER_PS2_KEYBOARD_H
#define DRIVER_PS2_KEYBOARD_H

typedef void (*ps2_keyboard_set_line_low_fn)(void* context, unsigned char low);
typedef unsigned char (*ps2_keyboard_read_line_fn)(void* context);
typedef void (*ps2_keyboard_delay_fn)(void* context);

typedef struct {
    void* context;
    ps2_keyboard_set_line_low_fn set_clock_low;
    ps2_keyboard_set_line_low_fn set_data_low;
    ps2_keyboard_read_line_fn read_clock;
    ps2_keyboard_read_line_fn read_data;
    ps2_keyboard_delay_fn delay;
} ps2_keyboard_driver_t;

void ps2_keyboard_init(ps2_keyboard_driver_t* driver);
unsigned char ps2_keyboard_send_command(ps2_keyboard_driver_t* driver, unsigned char command);
unsigned char ps2_keyboard_read_scancode(ps2_keyboard_driver_t* driver, unsigned char* scancode);
unsigned char ps2_keyboard_read_char(ps2_keyboard_driver_t* driver, char* c);
char ps2_keyboard_getc(ps2_keyboard_driver_t* driver);

#endif
