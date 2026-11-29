#ifndef ADAPTER_PROTOCOL_H
#define ADAPTER_PROTOCOL_H

#define ADAPT_MSG_NONE        0x00
#define ADAPT_MSG_KEY_DOWN    0x10
#define ADAPT_MSG_KEY_UP      0x11
#define ADAPT_MSG_KEY_CHAR    0x12
#define ADAPT_MSG_KEY_NAV     0x13
#define ADAPT_MSG_SNES_STATE  0x20
#define ADAPT_MSG_MOUSE_MOVE  0x30
#define ADAPT_MSG_MOUSE_BTN   0x31
#define ADAPT_MSG_MOUSE_WHEEL 0x32
#define ADAPT_MSG_STATUS      0x7F
#define ADAPT_STATUS_INPUT_LOST 0x01
#define ADAPT_STATUS_PS2_RX_ERROR 0xE1

#define ADAPT_DEV_KEYBOARD 0
#define ADAPT_DEV_SNES1    1
#define ADAPT_DEV_SNES2    2
#define ADAPT_DEV_SNES3    3
#define ADAPT_DEV_SNES4    4
#define ADAPT_DEV_MOUSE    5

#define ADAPT_KEY_LEFT    1
#define ADAPT_KEY_RIGHT   2
#define ADAPT_KEY_UP      3
#define ADAPT_KEY_DOWN    4

typedef struct {
    unsigned char type;
    unsigned char device;
    unsigned char value_lo;
    unsigned char value_hi;
} adapter_message_t;

#endif
