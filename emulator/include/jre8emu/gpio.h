#ifndef JRE8EMU_GPIO_H
#define JRE8EMU_GPIO_H
#include "rtc.h"
#include "adapter.h"
typedef struct { uint8_t control, latch[3]; } emu_ppi;
typedef struct {
    emu_ppi ppi[2];
    emu_rtc rtc;
    uint32_t input[16], shift;
    unsigned input_head, input_count, bit;
    bool latch, clock, active;
    uint8_t lcd_ddram[128], lcd_cgram[64], lcd_address, lcd_control;
    uint8_t lcd_write, lcd_read, lcd_nibble, lcd_display, lcd_shift, lcd_function;
    bool lcd_four_bit, lcd_half, lcd_read_half, lcd_cgram_mode;
    emu_tick now, lcd_busy;
    emu_adapter adapter;
} emu_gpio;
void emu_gpio_init(emu_gpio *gpio);
void emu_gpio_reset(emu_gpio *gpio);
emu_result emu_gpio_advance(emu_gpio *gpio, emu_tick until);
emu_result emu_gpio_access(emu_gpio *gpio,uint8_t reg,emu_direction direction,uint8_t *data);
uint8_t emu_gpio_peek(const emu_gpio *gpio,uint8_t reg);
emu_result emu_gpio_queue_input(emu_gpio *gpio,uint32_t packet);
#endif
