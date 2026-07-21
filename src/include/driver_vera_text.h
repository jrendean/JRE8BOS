#ifndef DRIVER_VERA_TEXT_H
#define DRIVER_VERA_TEXT_H

typedef void (*vera_write_register_fn)(void* context, unsigned char reg, unsigned char value);
typedef unsigned char (*vera_read_register_fn)(void* context, unsigned char reg);
typedef void (*vera_delay_fn)(void* context);

typedef struct {
    void* context;
    vera_write_register_fn write_register;
    vera_read_register_fn read_register;
    unsigned char columns;
    unsigned char rows;
    unsigned char default_color;
    unsigned long map_base;
    unsigned char l0_config;
    unsigned char l0_tilebase;
    unsigned char cursor_x;
    unsigned char cursor_y;
    unsigned char scroll_row;
} vera_text_driver_t;

void vera_text_init(vera_text_driver_t* driver);
void vera_text_clear(vera_text_driver_t* driver);
void vera_text_set_color(vera_text_driver_t* driver, unsigned char color);
void vera_text_set_cursor(vera_text_driver_t* driver, unsigned char x, unsigned char y);
void vera_text_putc(vera_text_driver_t* driver, char c);
void vera_text_puts(vera_text_driver_t* driver, const char* s);

#endif
