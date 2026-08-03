#ifndef ADAPTER_PROTOCOL_H
#define ADAPTER_PROTOCOL_H

#define ADAPT_MSG_NONE        0x00
#define ADAPT_MSG_KEY_DOWN    0x10
#define ADAPT_MSG_KEY_UP      0x11
#define ADAPT_MSG_KEY_CHAR    0x12
#define ADAPT_MSG_SNES_STATE  0x20
#define ADAPT_MSG_STATUS      0x7F

#define ADAPT_DEV_KEYBOARD 0
#define ADAPT_DEV_SNES1    1
#define ADAPT_DEV_SNES2    2

typedef struct {
    unsigned char type;
    unsigned char device;
    unsigned char value_lo;
    unsigned char value_hi;
} adapter_message_t;

#endif
