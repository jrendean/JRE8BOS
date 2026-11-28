#ifndef DRIVER_INPUT_ADAPTER_H
#define DRIVER_INPUT_ADAPTER_H

#define INPUT_ADAPTER_MSG_NONE       0x00
#define INPUT_ADAPTER_MSG_KEY_DOWN   0x10
#define INPUT_ADAPTER_MSG_KEY_UP     0x11
#define INPUT_ADAPTER_MSG_KEY_CHAR   0x12
#define INPUT_ADAPTER_MSG_KEY_NAV    0x13
#define INPUT_ADAPTER_MSG_SNES_STATE 0x20
#define INPUT_ADAPTER_MSG_MOUSE_MOVE 0x30
#define INPUT_ADAPTER_MSG_MOUSE_BTN  0x31
#define INPUT_ADAPTER_MSG_MOUSE_WHEEL 0x32
#define INPUT_ADAPTER_MSG_STATUS     0x7F
#define INPUT_ADAPTER_STATUS_INPUT_LOST 0x01

#define INPUT_ADAPTER_DEV_KEYBOARD 0
#define INPUT_ADAPTER_DEV_SNES1    1
#define INPUT_ADAPTER_DEV_SNES2    2
#define INPUT_ADAPTER_DEV_SNES3    3
#define INPUT_ADAPTER_DEV_SNES4    4
#define INPUT_ADAPTER_DEV_MOUSE    5

#define INPUT_ADAPTER_KEY_LEFT    1
#define INPUT_ADAPTER_KEY_RIGHT   2
#define INPUT_ADAPTER_KEY_UP      3
#define INPUT_ADAPTER_KEY_DOWN    4

typedef struct {
    unsigned char type;
    unsigned char device;
    unsigned char value_lo;
    unsigned char value_hi;
} input_adapter_message_t;

void input_adapter_init(void);
unsigned char input_adapter_ready(void);
unsigned char input_adapter_read_data_line(void);
void input_adapter_read_message(input_adapter_message_t* message);

#endif
