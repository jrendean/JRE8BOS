#include "driver_input_adapter.h"
#include "platform.h"
#include "sys_input.h"

#define SYS_INPUT_CHAR_QUEUE_SIZE 32
#define SYS_INPUT_CHAR_QUEUE_MASK (SYS_INPUT_CHAR_QUEUE_SIZE - 1)
#define SYS_INPUT_ADAPTER_BAD_LIMIT 4

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif

static char sys_input_char_queue[SYS_INPUT_CHAR_QUEUE_SIZE];
static unsigned char sys_input_char_head;
static unsigned char sys_input_char_tail;
static unsigned char sys_input_adapter_bad_count;

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif

void sys_input_init(void) {
    sys_input_char_head = 0;
    sys_input_char_tail = 0;
    sys_input_adapter_bad_count = 0;
    platform_input_adapter_init();
}

static unsigned char sys_input_queue_pop(char* c) {
    if (sys_input_char_head == sys_input_char_tail) {
        return 0;
    }

    *c = sys_input_char_queue[sys_input_char_tail];
    sys_input_char_tail = (unsigned char)((sys_input_char_tail + 1) &
                                          SYS_INPUT_CHAR_QUEUE_MASK);
    return 1;
}

static void sys_input_queue_push(char c) {
    unsigned char next = (unsigned char)((sys_input_char_head + 1) &
                                         SYS_INPUT_CHAR_QUEUE_MASK);

    if (next == sys_input_char_tail) {
        return;
    }

    sys_input_char_queue[sys_input_char_head] = c;
    sys_input_char_head = next;
}

static unsigned char sys_input_adapter_message_valid(const input_adapter_message_t* message) {
    switch (message->type) {
        case INPUT_ADAPTER_MSG_KEY_DOWN:
        case INPUT_ADAPTER_MSG_KEY_UP:
        case INPUT_ADAPTER_MSG_KEY_CHAR:
        case INPUT_ADAPTER_MSG_SNES_STATE:
        case INPUT_ADAPTER_MSG_MOUSE_MOVE:
        case INPUT_ADAPTER_MSG_MOUSE_BTN:
        case INPUT_ADAPTER_MSG_STATUS:
            return 1;
        default:
            return 0;
    }
}

static void sys_input_drain_adapter(void) {
    input_adapter_message_t message;
    unsigned char polls = 16;

    while (sys_input_adapter_bad_count < SYS_INPUT_ADAPTER_BAD_LIMIT &&
           polls != 0 &&
           platform_input_adapter_ready()) {
        polls--;
        platform_input_adapter_read_message(&message);
        if (message.type == INPUT_ADAPTER_MSG_NONE ||
            !sys_input_adapter_message_valid(&message)) {
            sys_input_adapter_bad_count++;
            continue;
        }
        sys_input_adapter_bad_count = 0;
        if (message.type == INPUT_ADAPTER_MSG_KEY_CHAR &&
            message.device == INPUT_ADAPTER_DEV_KEYBOARD) {
            sys_input_queue_push((char)message.value_lo);
        }
    }
}

unsigned char sys_input_getc_nonblocking(char* c) {
    if (sys_input_queue_pop(c)) {
        return 1;
    }

    if (platform_console_has_input()) {
        *c = platform_console_getc();
        return 1;
    }

    sys_input_drain_adapter();
    return sys_input_queue_pop(c);
}

char sys_input_getc(void) {
    char c;

    while (!sys_input_getc_nonblocking(&c)) {
    }

    return c;
}
