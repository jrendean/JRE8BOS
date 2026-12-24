#include "driver_input_adapter.h"
#include "platform.h"
#include "sys_input.h"

#define SYS_INPUT_EVENT_QUEUE_SIZE 32
#define SYS_INPUT_EVENT_QUEUE_MASK (SYS_INPUT_EVENT_QUEUE_SIZE - 1)
#define SYS_INPUT_ADAPTER_BAD_LIMIT 4

#define SYS_INPUT_UART_IDLE       0
#define SYS_INPUT_UART_ESCAPE     1
#define SYS_INPUT_UART_CSI        2
/* Rev4 SCANLINE_L is read-only, independent of CTRL/IRQ acknowledgement.
 * 256 observed VGA lines give about 8.2 ms (up to 8.7 ms across blanking).
 * Reference: fvdhoef/vera-module rev4/doc/VERA Programmer's Reference.md.
 * This bounded lookahead starts only after receiving ESC; idle polls never
 * wait or read VERA. Continuously sampling here avoids frame-rate aliasing
 * when an application polls input only once per video/audio update. */
#define SYS_INPUT_UART_GRACE_LINES 256U
#define SYS_INPUT_UART_STALL_READS 1024U

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(push, "HIGHBSS")
#endif

static unsigned char sys_input_get_console_event(sys_input_event_t* event);

static sys_input_event_t sys_input_event_queue[SYS_INPUT_EVENT_QUEUE_SIZE];
static unsigned char sys_input_event_head;
static unsigned char sys_input_event_tail;
static unsigned char sys_input_adapter_bad_count;
static unsigned char sys_input_loss_pending;
static unsigned char sys_input_uart_state;
static unsigned char sys_input_prefer_adapter;

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma bss-name(pop)
#endif
/* The existing high workspace is full. New preference state stays in the
 * ordinary low BSS, which is preserved across application/overlay calls. */
static unsigned char sys_input_wheel_inverted;

void sys_input_init(void) {
    sys_input_event_head = 0;
    sys_input_event_tail = 0;
    sys_input_adapter_bad_count = 0;
    sys_input_loss_pending = 0;
    sys_input_uart_state = SYS_INPUT_UART_IDLE;
    sys_input_prefer_adapter = 0;
    sys_input_wheel_inverted = 0;
    platform_input_adapter_init();
}

void sys_input_set_wheel_inverted(unsigned char inverted) {
    sys_input_wheel_inverted=inverted;
}

static unsigned char sys_input_queue_pop(sys_input_event_t* event) {
    if (sys_input_event_head == sys_input_event_tail) {
        return 0;
    }

    *event = sys_input_event_queue[sys_input_event_tail];
    sys_input_event_tail = (unsigned char)((sys_input_event_tail + 1) &
                                           SYS_INPUT_EVENT_QUEUE_MASK);
    return 1;
}

static void sys_input_queue_push(sys_input_event_type_t type, char character) {
    unsigned char next = (unsigned char)((sys_input_event_head + 1) &
                                         SYS_INPUT_EVENT_QUEUE_MASK);

    if (next == sys_input_event_tail) {
        return;
    }

    sys_input_event_queue[sys_input_event_head].type = type;
    sys_input_event_queue[sys_input_event_head].character = character;
    sys_input_event_head = next;
}

static unsigned char sys_input_adapter_message_valid(unsigned char type) {
    /* Protocol groups: keyboard $10-$13, mouse $30-$32, plus SNES/status. */
    return (unsigned char)((type & 0xFC) == INPUT_ADAPTER_MSG_KEY_DOWN ||
        type == INPUT_ADAPTER_MSG_SNES_STATE ||
        (type & 0xFE) == INPUT_ADAPTER_MSG_MOUSE_MOVE ||
        type == INPUT_ADAPTER_MSG_MOUSE_WHEEL ||
        type == INPUT_ADAPTER_MSG_STATUS);
}

static unsigned char sys_input_poll_adapter_event(input_adapter_message_t* event) {
    if(sys_input_loss_pending) {
        sys_input_loss_pending=0;
        event->type=INPUT_ADAPTER_MSG_STATUS; event->device=0;
        event->value_lo=INPUT_ADAPTER_STATUS_INPUT_LOST; event->value_hi=0;
        return 1;
    }
    /* A noisy/disconnected adapter gets bounded retries, never a permanent
     * lockout. Reuse the counter as a cooldown; unsigned wrap permits a probe. */
    if (sys_input_adapter_bad_count >= SYS_INPUT_ADAPTER_BAD_LIMIT) {
        ++sys_input_adapter_bad_count;
        return 0;
    }
    if (!platform_input_adapter_ready()) {
        return 0;
    }

    platform_input_adapter_read_message(event);
    if (!sys_input_adapter_message_valid(event->type)) {
        sys_input_adapter_bad_count++;
        event->value_hi = event->type;
        event->type = INPUT_ADAPTER_MSG_STATUS;
        event->device = INPUT_ADAPTER_DEV_KEYBOARD;
        event->value_lo = INPUT_ADAPTER_STATUS_BAD_FRAME;
        sys_input_loss_pending=1;
        return 1;
    }

    sys_input_adapter_bad_count = 0;
    if(sys_input_wheel_inverted && event->type==INPUT_ADAPTER_MSG_MOUSE_WHEEL &&
       event->device==INPUT_ADAPTER_DEV_MOUSE && !event->value_hi) {
        /* Negating -128 would retain its sign in a signed byte. Saturate that
         * one endpoint; every ordinary wheel delta retains its magnitude. */
        event->value_lo=event->value_lo==128?127:(unsigned char)(0-event->value_lo);
    }
    return 1;
}

#ifdef __CC65__
#pragma static-locals(on)
#endif
static void sys_input_drain_adapter(void) {
    input_adapter_message_t message;
    unsigned char polls = 16;

    while (polls != 0 && sys_input_poll_adapter_event(&message)) {
        polls--;
        if (message.type == INPUT_ADAPTER_MSG_KEY_CHAR &&
            message.device == INPUT_ADAPTER_DEV_KEYBOARD) {
            char character = (char)message.value_lo;
            sys_input_event_type_t type =
                character == '\r' || character == '\n' ? SYS_INPUT_EVENT_ENTER :
                (character == 8 || (unsigned char)character == 127 ?
                 SYS_INPUT_EVENT_BACKSPACE : SYS_INPUT_EVENT_CHAR);

            sys_input_queue_push(type, character);
        } else if (message.type == INPUT_ADAPTER_MSG_KEY_NAV &&
                   message.device == INPUT_ADAPTER_DEV_KEYBOARD &&
                   message.value_lo >= INPUT_ADAPTER_KEY_LEFT &&
                   message.value_lo <= INPUT_ADAPTER_KEY_DOWN) {
            sys_input_queue_push((sys_input_event_type_t)(SYS_INPUT_EVENT_LEFT +
                                                           message.value_lo -
                                                           INPUT_ADAPTER_KEY_LEFT),
                                 0);
        }
    }
}
#ifdef __CC65__
#pragma static-locals(off)
#endif

#ifdef __CC65__
/* This entry owns shared stream state and is nonreentrant. Its small pending
 * console event can use resident storage instead of repeated stack indexing. */
#pragma static-locals(on)
#endif
unsigned char sys_input_poll_event(input_adapter_message_t* event) {
    sys_input_event_t queued;

    if (event == 0) {
        return 0;
    }
    /* Alternate attempts so continuously ready sources both make progress. */
    sys_input_prefer_adapter ^= 1;
    if (sys_input_prefer_adapter && sys_input_poll_adapter_event(event)) {
        return 1;
    }
    if (!sys_input_get_console_event(&queued)) {
        return sys_input_poll_adapter_event(event);
    }
    event->type = INPUT_ADAPTER_MSG_KEY_CHAR;
    event->device = INPUT_ADAPTER_DEV_KEYBOARD;
    event->value_hi = 0;
    /* Preserve characters/navigation read ahead by console_getline(). */
    if (queued.type >= SYS_INPUT_EVENT_LEFT && queued.type <= SYS_INPUT_EVENT_DOWN) {
        event->type = INPUT_ADAPTER_MSG_KEY_NAV;
        event->value_lo = (unsigned char)(queued.type - SYS_INPUT_EVENT_LEFT + INPUT_ADAPTER_KEY_LEFT);
    } else {
        event->value_lo = (unsigned char)queued.character;
    }
    return 1;
}
#ifdef __CC65__
#pragma static-locals(off)
#endif

static unsigned char sys_input_decode_uart_char(char character,
                                                sys_input_event_t* event) {
    if (sys_input_uart_state == SYS_INPUT_UART_IDLE) {
        if ((unsigned char)character == 0x1B) {
            sys_input_uart_state = SYS_INPUT_UART_ESCAPE;
            return 0;
        }
        event->type = character == '\r' || character == '\n' ?
            SYS_INPUT_EVENT_ENTER :
            (character == 8 || (unsigned char)character == 127 ?
             SYS_INPUT_EVENT_BACKSPACE : SYS_INPUT_EVENT_CHAR);
        event->character = character;
        return 1;
    }

    if (sys_input_uart_state == SYS_INPUT_UART_ESCAPE) {
        if (character == '[') {
            sys_input_uart_state = SYS_INPUT_UART_CSI;
            return 0;
        }
        sys_input_uart_state = SYS_INPUT_UART_IDLE;
        sys_input_queue_push(SYS_INPUT_EVENT_CHAR, character);
        event->type = SYS_INPUT_EVENT_CHAR;
        event->character = 0x1B;
        return 1;
    }

    /* IDLE and ESCAPE returned above; the only remaining state is CSI. */
    {
        sys_input_uart_state = SYS_INPUT_UART_IDLE;
        switch (character) {
            case 'A': event->type = SYS_INPUT_EVENT_UP; break;
            case 'B': event->type = SYS_INPUT_EVENT_DOWN; break;
            case 'C': event->type = SYS_INPUT_EVENT_RIGHT; break;
            case 'D': event->type = SYS_INPUT_EVENT_LEFT; break;
            default:
                event->type = SYS_INPUT_EVENT_CHAR;
                event->character = 0x1B;
                sys_input_queue_push(SYS_INPUT_EVENT_CHAR, character);
                return 1;
        }
        event->character = 0;
        return 1;
    }

}

static unsigned char sys_input_get_console_event(sys_input_event_t* event) {
    char character;
    unsigned char previous,now;
    unsigned int lines,stalled;

    if (sys_input_queue_pop(event)) {
        return 1;
    }

    if (platform_console_has_input()) {
        character = platform_console_getc();
        if(sys_input_decode_uart_char(character,event)) return 1;
        /* Finish one ambiguous serial key in a bounded transaction. Ordinary
         * characters and adapter input retain their existing fast paths. */
        previous=platform_vera_read_reg(8);lines=0;stalled=0;
        while(sys_input_uart_state!=SYS_INPUT_UART_IDLE) {
            /* Already available continuation bytes win over expiry. */
            if(platform_console_has_input() &&
               sys_input_decode_uart_char(platform_console_getc(),event)) return 1;
            now=platform_vera_read_reg(8);
            if(now!=previous) {
                lines+=(unsigned char)(now-previous);previous=now;stalled=0;
            } else ++stalled;
            /* The loop bound contains a missing/stopped raster clock; it is
             * not the normal timeout and makes no CPU-speed timing promise. */
            if(lines>=SYS_INPUT_UART_GRACE_LINES || stalled==SYS_INPUT_UART_STALL_READS) {
                sys_input_uart_state=SYS_INPUT_UART_IDLE;
                event->type=SYS_INPUT_EVENT_CHAR;event->character=0x1B;return 1;
            }
        }
    }

    return 0;
}

unsigned char sys_input_get_event_nonblocking(sys_input_event_t* event) {
    if (event == 0) {
        return 0;
    }
    if (sys_input_get_console_event(event)) {
        return 1;
    }
    sys_input_drain_adapter();
    return sys_input_queue_pop(event);
}

void sys_input_get_event(sys_input_event_t* event) {
    while (!sys_input_get_event_nonblocking(event)) {
    }
}
