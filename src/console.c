#include "console.h"
#include "boot_services.h"
#if defined(JRE8BOS_SYSTEM)
#include "sys_input.h"
#include "commands.h"
#include "transient.h"
#include "sys_util.h"
#include <string.h>
#endif

void console_init(void) {
    boot_console_init();
    boot_vera_init();
}

unsigned char console_probe_vera(void) {
    unsigned char old_value = boot_vera_read_reg(0x00);
    unsigned char read_value;

    boot_vera_write_reg(0x00, 0x12);
    read_value = boot_vera_read_reg(0x00);
    boot_vera_write_reg(0x00, old_value);

    return (unsigned char)(read_value == 0x12);
}

void console_putc(char c) {
    if (c == '\n') {
        boot_console_putc('\r');
    }
    boot_console_putc(c);
    boot_vera_putc(c);
}

void console_puts(const char* s) {
    while (*s != '\0') {
        console_putc(*s++);
    }
}

void console_put_hex8(unsigned char value) {
    unsigned char nibble;

    nibble = (unsigned char)((value >> 4) & 0x0F);
    console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));

    nibble = (unsigned char)(value & 0x0F);
    console_putc((char)(nibble < 10 ? '0' + nibble : 'A' + nibble - 10));
}

void console_put_hex16(unsigned int value) {
    console_put_hex8((unsigned char)(value >> 8));
    console_put_hex8((unsigned char)value);
}

void console_put_dec16(unsigned int value) {
    static const unsigned int divisors[] = {
        10000U,
        1000U,
        100U,
        10U
    };
    unsigned char i;
    unsigned char started = 0;

    for (i = 0; i < sizeof(divisors) / sizeof(divisors[0]); i++) {
        unsigned char digit = 0;
        while (value >= divisors[i]) {
            value -= divisors[i];
            digit++;
        }
        if (digit != 0 || started) {
            console_putc((char)('0' + digit));
            started = 1;
        }
    }

    console_putc((char)('0' + (unsigned char)value));
}

#if !defined(JRE8BOS_SYSTEM)
void console_dump_byte(const char* name, unsigned char value) {
    console_puts(name);
    console_putc('=');
    console_put_hex8(value);
    console_putc(' ');
}

void console_dump_pair(const char* name, unsigned int value) {
    console_puts(name);
    console_putc('=');
    console_put_hex16(value);
    console_putc(' ');
}
#endif

#if defined(JRE8BOS_SYSTEM)

#define CONSOLE_HISTORY_COUNT 4
#define CONSOLE_HISTORY_MAX TRANSIENT_CMDLINE_MAX
#define CONSOLE_VERA_REG_ADDR_L 0x00
#define CONSOLE_VERA_REG_ADDR_M 0x01
#define CONSOLE_VERA_REG_ADDR_H 0x02
#define CONSOLE_VERA_REG_DATA0  0x03
#define CONSOLE_VERA_REG_CTRL   0x05
#define CONSOLE_VERA_REG_DC_VIDEO 0x09
#define CONSOLE_VERA_ADDR_INC_1 0x10
#define CONSOLE_VERA_DC_VIDEO_SPRITES 0x40
#define CONSOLE_VERA_CURSOR_SPRITE 1
#define CONSOLE_VERA_CURSOR_IMAGE_ADDR 0x1C020UL
#define CONSOLE_VERA_SPRITE_ATTR_ADDR 0x1FC00UL

static char console_history[CONSOLE_HISTORY_COUNT][CONSOLE_HISTORY_MAX];
static char console_history_draft[CONSOLE_HISTORY_MAX];
static unsigned char console_history_count;
static unsigned char console_history_next;
static unsigned char console_vera_cursor_ready;
static void console_editor_copy(char* dst, const char* src, int length) {
    memcpy(dst, src, (unsigned int)length);
    dst[length] = '\0';
}

static unsigned char console_history_matches(const char* line) {
    const char* previous;

    if (console_history_count == 0) {
        return 0;
    }
    previous = console_history[(console_history_next + CONSOLE_HISTORY_COUNT - 1) %
                               CONSOLE_HISTORY_COUNT];
    return (unsigned char)(sys_strcmp(previous, line) == 0);
}

static void console_history_add(const char* line, int length) {
    if (length == 0 || console_history_matches(line)) {
        return;
    }

    console_editor_copy(console_history[console_history_next], line, length);
    console_history_next = (unsigned char)((console_history_next + 1) %
                                           CONSOLE_HISTORY_COUNT);
    if (console_history_count < CONSOLE_HISTORY_COUNT) {
        console_history_count++;
    }
}

static void console_editor_move_left(int count) {
    while (count-- > 0) {
        /* Serial backspace moves only; VERA uses its private cursor-left code. */
        boot_console_putc('\b');
        boot_vera_putc(0x1D);
    }
}

static void console_vera_set_address(unsigned long address) {
    boot_vera_write_reg(CONSOLE_VERA_REG_CTRL, 0x00);
    boot_vera_write_reg(CONSOLE_VERA_REG_ADDR_L, (unsigned char)address);
    boot_vera_write_reg(CONSOLE_VERA_REG_ADDR_M, (unsigned char)(address >> 8));
    boot_vera_write_reg(CONSOLE_VERA_REG_ADDR_H,
                        (unsigned char)(CONSOLE_VERA_ADDR_INC_1 | (address >> 16)));
}

static void console_vera_write_cursor_sprite(unsigned int x,
                                             unsigned char y,
                                             unsigned char enabled) {
    unsigned long attr_addr = CONSOLE_VERA_SPRITE_ATTR_ADDR +
                              ((unsigned long)CONSOLE_VERA_CURSOR_SPRITE * 8UL);

    console_vera_set_address(attr_addr);
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0,
                        (unsigned char)(CONSOLE_VERA_CURSOR_IMAGE_ADDR >> 5));
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0,
                        (unsigned char)((CONSOLE_VERA_CURSOR_IMAGE_ADDR >> 13) & 0x0F));
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0, (unsigned char)x);
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0, (unsigned char)(x >> 8));
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0, y);
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0, 0x00);
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0, enabled ? 0x0C : 0x00);
    boot_vera_write_reg(CONSOLE_VERA_REG_DATA0, 0x00);
}

static void console_vera_init_cursor(void) {
    unsigned char i;

    if (console_vera_cursor_ready) {
        return;
    }
    console_vera_set_address(CONSOLE_VERA_CURSOR_IMAGE_ADDR);
    for (i = 0; i < 32; i++) {
        /* Four solid bytes on the underline row of the 8x8, 4bpp sprite. */
        boot_vera_write_reg(CONSOLE_VERA_REG_DATA0,
                            (unsigned char)((i & 0xFC) == 24 ? 0xFF : 0));
    }
    boot_vera_write_reg(CONSOLE_VERA_REG_CTRL, 0x00);
    boot_vera_write_reg(CONSOLE_VERA_REG_DC_VIDEO,
                        (unsigned char)(boot_vera_read_reg(CONSOLE_VERA_REG_DC_VIDEO) |
                                        CONSOLE_VERA_DC_VIDEO_SPRITES));
    console_vera_cursor_ready = 1;
}

static void console_editor_draw_vera_cursor(void) {
    console_vera_init_cursor();
    console_vera_write_cursor_sprite((unsigned int)vera_get_cursor_x() << 3,
                                     (unsigned char)(vera_get_cursor_y() << 3),
                                     1);
}

static void console_editor_hide_vera_cursor(void) {
    if (console_vera_cursor_ready) {
        console_vera_write_cursor_sprite(0, 0, 0);
    }
}

#ifdef __CC65__
/* Replacement and navigation finish synchronously and never call back into
 * the editor. Keep their scratch out of the software stack on 6502. */
#pragma static-locals(push, on)
#endif
/* Keep the shared prefix on screen. Echo only the changed tail, erase
 * excess old cells and position the cursor on the restored draft/word. */
static void console_editor_replace(char* buffer, int* length, int* cursor,
                                   const char* replacement, int position, int maxlen) {
    int first=0, end=sys_strlen(replacement), old=*length;
    if(end>=maxlen) end=maxlen-1;
    while(first<end && buffer[first]==replacement[first]) ++first;
    if(first>*cursor) first=*cursor;
    console_editor_move_left(*cursor-first);
    console_editor_copy(buffer,replacement,end);
    *length=end;
    for(;first<end;++first) console_putc(buffer[first]);
    while(first<old) { console_putc(' '); ++first; }
    *cursor=position<end?position:end;
    console_editor_move_left(first-*cursor);
}

/* Offset zero is the draft. Search the original prefix through the cursor,
 * never the text of the last returned match. */
static unsigned char console_history_find(unsigned char offset, unsigned char older,
                                          unsigned char prefix) {
    unsigned char next=offset,i;
    const char* entry;
    for (;;) {
        if(older) {
            if(next==console_history_count) return offset;
            ++next;
        } else if(!--next) return 0;
        entry=console_history[(console_history_next+CONSOLE_HISTORY_COUNT-next)%CONSOLE_HISTORY_COUNT];
        for(i=0;i<prefix;++i) {
            if(sys_ascii_upper_char(entry[i])!=sys_ascii_upper_char(console_history_draft[i])) break;
        }
        if(i==prefix) return next;
    }
}

#ifdef __CC65__
#pragma static-locals(pop)
#endif

static void console_editor_insert(char* buffer, int* length, int* cursor, char character) {
    int i;

    for (i = *length; i > *cursor; i--) {
        buffer[i] = buffer[i - 1];
    }
    buffer[*cursor] = character;
    (*length)++;
    buffer[*length] = '\0';

    console_putc(character);
    for (i = *cursor + 1; i < *length; i++) {
        console_putc(buffer[i]);
    }
    console_editor_move_left(*length - *cursor - 1);
    (*cursor)++;
}

static void console_editor_delete(char* buffer, int* length, int* cursor) {
    int i;

    for (i = *cursor; i < *length - 1; i++) {
        buffer[i] = buffer[i + 1];
    }
    (*length)--;
    buffer[*length] = '\0';

    for (i = *cursor; i < *length; i++) {
        console_putc(buffer[i]);
    }
    console_putc(' ');
    console_editor_move_left(*length - *cursor + 1);
}

static void console_getline_editor(char* buffer, int maxlen, unsigned char history_enabled) {
    int i = 0;
    int cursor = 0;
    unsigned char history_offset = 0;
    unsigned char draft_cursor = 0;

    if (buffer == 0 || maxlen < 2) {
        return;
    }
    buffer[0] = '\0';
    console_editor_draw_vera_cursor();

    while (1) {
        sys_input_event_t event;

        sys_input_get_event(&event);
        if (event.type == SYS_INPUT_EVENT_ENTER) {
            console_editor_hide_vera_cursor();
            console_putc('\n');
            if (history_enabled) {
                console_history_add(buffer, i);
            }
            return;
        }

        if (event.type == SYS_INPUT_EVENT_CHAR) {
            if (history_enabled && event.character=='\t') {
                unsigned char position=commands_complete(buffer,(unsigned char)cursor);
                if(position && position<maxlen && sys_strlen(transient_command_line)<(unsigned int)maxlen) {
                    history_offset=0;
                    console_editor_replace(buffer,&i,&cursor,transient_command_line,position,maxlen);
                }
            } else if (i < maxlen - 1) {
                history_offset = 0;
                console_editor_insert(buffer, &i, &cursor, event.character);
            }
            console_editor_draw_vera_cursor();
            continue;
        }

        if (event.type == SYS_INPUT_EVENT_BACKSPACE) {
            if (cursor > 0) {
                history_offset = 0;
                cursor--;
                console_putc('\b');
                console_editor_delete(buffer, &i, &cursor);
            }
            console_editor_draw_vera_cursor();
            continue;
        }

        if (event.type == SYS_INPUT_EVENT_LEFT) {
            if (cursor > 0) {
                console_editor_move_left(1);
                cursor--;
            }
            console_editor_draw_vera_cursor();
            continue;
        }

        if (event.type == SYS_INPUT_EVENT_RIGHT) {
            if (cursor < i) {
                console_putc(buffer[cursor]);
                cursor++;
            }
            console_editor_draw_vera_cursor();
            continue;
        }

        if (history_enabled && (event.type==SYS_INPUT_EVENT_UP ||
                               (event.type==SYS_INPUT_EVENT_DOWN && history_offset))) {
            unsigned char next;
            if(!history_offset) {
                draft_cursor=(unsigned char)cursor;
                console_editor_copy(console_history_draft,buffer,i);
            }
            next=console_history_find(history_offset,event.type==SYS_INPUT_EVENT_UP,draft_cursor);
            if(next!=history_offset) {
                history_offset=next;
                console_editor_replace(buffer,&i,&cursor,
                    next?console_history[(console_history_next+CONSOLE_HISTORY_COUNT-next)%CONSOLE_HISTORY_COUNT]:
                         console_history_draft,
                    next?maxlen:draft_cursor,maxlen);
            }
        }
        console_editor_draw_vera_cursor();
    }
}

void console_getline(char* buffer, int maxlen) {
    console_getline_editor(buffer, maxlen, 0);
}

void console_getline_shell(char* buffer, int maxlen) {
    console_getline_editor(buffer, maxlen>CONSOLE_HISTORY_MAX?CONSOLE_HISTORY_MAX:maxlen, 1);
}

#else

void console_getline(char* buffer, int maxlen) {
    int i = 0;

    while (i < maxlen - 1) {
        char c = boot_console_getc();

        if (c == '\r' || c == '\n') {
            console_putc('\n');
            break;
        }

        if (c == 8 || c == 127) {
            if (i > 0) {
                i--;
                console_puts("\b \b");
            }
            continue;
        }

        buffer[i++] = c;
        console_putc(c);
    }

    buffer[i] = '\0';
}

void console_getline_shell(char* buffer, int maxlen) {
    console_getline(buffer, maxlen);
}

#endif
