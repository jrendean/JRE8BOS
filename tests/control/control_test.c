#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_control.h"
#include "app_resource.h"
#include "app_vera_gfx.h"
#include "sys_input.h"

static unsigned char serial[32], serial_head, serial_tail;
static input_adapter_message_t adapter[32];
static unsigned char adapter_head, adapter_tail;
static unsigned char reads, closed, freed, allocated, uploaded;
static unsigned int uploaded_bytes;
static unsigned char scenario;
static unsigned int file_offset;
static unsigned char vera_registers[32], vera_palette[512];
static unsigned long vera_address;
static app_vera_display_state_t saved_display;

void platform_input_adapter_init(void) {}
unsigned char platform_input_adapter_ready(void) {
    return adapter_tail != adapter_head;
}
void platform_input_adapter_read_message(input_adapter_message_t* event) {
    *event = adapter[adapter_tail++];
}
unsigned char platform_console_has_input(void) { return serial_tail != serial_head; }
char platform_console_getc(void) { return (char)serial[serial_tail++]; }

void app_platform_vera_write_reg(unsigned char reg, unsigned char value) {
    vera_registers[reg] = value;
    if (reg == 0) vera_address = (vera_address & 0x1FF00UL) | value;
    if (reg == 1) vera_address = (vera_address & 0x100FFUL) | ((unsigned long)value << 8);
    if (reg == 2) vera_address = (vera_address & 0xFFFFUL) | ((unsigned long)(value & 1) << 16);
    if (reg == 3) {
        uploaded_bytes++;
        if (vera_address >= 0x1FA00UL && vera_address < 0x1FC00UL)
            vera_palette[(unsigned int)(vera_address - 0x1FA00UL)] = value;
        if (vera_registers[2] & 0x10) vera_address++;
    }
}
unsigned char app_platform_vera_read_reg(unsigned char reg) {
    unsigned char value;
    if (reg != 3) return vera_registers[reg];
    assert(vera_address >= 0x1FA00UL && vera_address < 0x1FC00UL);
    value = vera_palette[(unsigned int)(vera_address - 0x1FA00UL)];
    if ((vera_registers[2] & 0x10) && scenario != 3) vera_address++;
    return value;
}

static void reset_input(void) {
    serial_head = serial_tail = adapter_head = adapter_tail = 0;
    sys_input_init();
}
static void add_adapter(unsigned char type, unsigned char value) {
    input_adapter_message_t* event = &adapter[adapter_head++];
    event->type = type;
    event->device = INPUT_ADAPTER_DEV_KEYBOARD;
    event->value_lo = value;
    event->value_hi = 0;
}
static unsigned char valid_type(unsigned char type) {
    switch (type) {
    case 0x10: case 0x11: case 0x12: case 0x13:
    case 0x20: case 0x30: case 0x31: case 0x32: case 0x7F: return 1;
    default: return 0;
    }
}

static void test_routing(void) {
    input_adapter_message_t event;
    sys_input_event_t console;
    unsigned int type;
    unsigned char i;

    /* Verify every valid/invalid protocol type, not just a few examples. */
    for (type = 0; type < 256; type++) {
        reset_input();
        add_adapter((unsigned char)type, 3);
        assert(sys_input_poll_event(&event));
        if(valid_type((unsigned char)type)) assert(event.type==(unsigned char)type);
        else {
            assert(event.type==INPUT_ADAPTER_MSG_STATUS && event.device==0 &&
                   event.value_lo==INPUT_ADAPTER_STATUS_BAD_FRAME && event.value_hi==(unsigned char)type);
            assert(sys_input_poll_event(&event) && event.type==INPUT_ADAPTER_MSG_STATUS &&
                   event.value_lo==INPUT_ADAPTER_STATUS_INPUT_LOST && !event.value_hi);
        }
    }
    reset_input();
    assert(!sys_input_poll_event(0));
    assert(!sys_input_poll_event(&event));
    serial[serial_head++] = 3;
    assert(!sys_input_poll_event(0));
    assert(serial_tail == 0);
    assert(sys_input_poll_event(&event));
    assert(event.type == INPUT_ADAPTER_MSG_KEY_CHAR && event.device == 0);
    assert(event.value_lo == 3 && event.value_hi == 0);
    assert(app_control_event_is_abort(&event));
    event.device = INPUT_ADAPTER_DEV_MOUSE;
    assert(!app_control_event_is_abort(&event));
    event.device = 0;
    event.type = INPUT_ADAPTER_MSG_KEY_DOWN;
    assert(!app_control_event_is_abort(&event));
    assert(!app_control_event_is_abort(0));

    /* Simultaneously ready streams alternate instead of starving one source. */
    reset_input();
    for (i = 0; i < 8; i++) {
        serial[serial_head++] = 'u';
        add_adapter(INPUT_ADAPTER_MSG_KEY_CHAR, 'k');
    }
    for (i = 0; i < 16; i++) {
        assert(sys_input_poll_event(&event));
        assert(event.value_lo == ((i & 1) ? 'u' : 'k'));
    }

    /* Adapter characters/navigation read ahead by the line editor survive. */
    reset_input();
    add_adapter(INPUT_ADAPTER_MSG_KEY_CHAR, 'a');
    add_adapter(INPUT_ADAPTER_MSG_KEY_CHAR, 3);
    add_adapter(INPUT_ADAPTER_MSG_KEY_NAV, INPUT_ADAPTER_KEY_LEFT);
    assert(sys_input_get_event_nonblocking(&console));
    assert(console.type == SYS_INPUT_EVENT_CHAR && console.character == 'a');
    assert(sys_input_poll_event(&event) && app_control_event_is_abort(&event));
    assert(sys_input_poll_event(&event));
    assert(event.type == INPUT_ADAPTER_MSG_KEY_NAV && event.value_lo == INPUT_ADAPTER_KEY_LEFT);

    reset_input();
    serial[serial_head++] = 0x1B;
    serial[serial_head++] = '[';
    serial[serial_head++] = 'D';
    assert(!sys_input_poll_event(&event));
    assert(!sys_input_poll_event(&event));
    assert(sys_input_poll_event(&event));
    assert(event.type == INPUT_ADAPTER_MSG_KEY_NAV && event.value_lo == INPUT_ADAPTER_KEY_LEFT);
    /* Ctrl-C after a partial CSI sequence must not be lost. */
    serial[serial_head++] = 0x1B;
    serial[serial_head++] = '[';
    serial[serial_head++] = 3;
    assert(!sys_input_poll_event(&event));
    assert(!sys_input_poll_event(&event));
    assert(sys_input_poll_event(&event));
    assert(sys_input_poll_event(&event) && app_control_event_is_abort(&event));

    /* A disabled/broken adapter must not disable serial cancellation. */
    reset_input();
    for (i = 0; i < 4; i++) add_adapter(0, 0);
    for (i = 0; i < 8; i++) sys_input_poll_event(&event);
    add_adapter(INPUT_ADAPTER_MSG_KEY_CHAR, 'x');
    serial[serial_head++] = 3;
    assert(sys_input_poll_event(&event) && app_control_event_is_abort(&event));

    /* The same adapter recovers without sys_input_init/reboot after cooldown. */
    for(type=0;type<256;++type) {
        if(sys_input_poll_event(&event)) break;
    }
    assert(type<256 && event.type==INPUT_ADAPTER_MSG_KEY_CHAR && event.value_lo=='x');
    assert(adapter_tail==adapter_head);
    add_adapter(INPUT_ADAPTER_MSG_KEY_CHAR,'y');
    assert(sys_input_poll_event(&event) && event.value_lo=='y');

    os->input_poll = sys_input_poll_event;
    reset_input();
    serial[serial_head++] = 'x';
    serial[serial_head++] = 3;
    serial[serial_head++] = 'q';
    assert(!app_control_poll_abort());
    assert(app_control_poll_abort());
    assert(app_control_aborted());
    assert(app_control_poll_abort());
    assert(serial_tail == 2); /* Latched checks must not consume more input. */
}

static unsigned char abort_after_read(os_input_event_t* event) {
    if (scenario) return 0;
    if (!reads) return 0;
    event->type = INPUT_ADAPTER_MSG_KEY_CHAR;
    event->device = 0;
    event->value_lo = 3;
    event->value_hi = 0;
    return 1;
}
static fat_status_t open_file(const char* path, unsigned char* handle) {
    (void)path; *handle = 1; return FAT_OK;
}
static void close_file(unsigned char handle) { assert(handle == 1); closed++; }
static unsigned char alloc_bank(unsigned char* bank) { *bank = (unsigned char)(8 + allocated++); return MEMORY_BANK_OK; }
static unsigned char free_bank(unsigned char bank) { assert(bank >= 8 && bank < 12); freed++; return MEMORY_BANK_OK; }
static fat_status_t read_bank(unsigned char bank, unsigned int offset,
    unsigned char handle, unsigned int length, unsigned int* count) {
    assert(handle == 1);
    if (!scenario) {
        assert(bank == 8 && offset == 0 && length == 4096);
    } else {
        assert(bank == (unsigned char)(8 + (file_offset >> 14)));
        assert(offset == (file_offset & 0x3FFF));
        if (length > 38400U - file_offset) length = 38400U - file_offset;
        file_offset += length;
    }
    *count = length; reads++; return FAT_OK;
}
static unsigned char register_object(const char* name, unsigned int size,
    const unsigned char* banks, unsigned char bank_count, unsigned char* id) {
    assert(strcmp(name, "TEST.BIN") == 0);
    assert(size == 38400U && bank_count == 3);
    assert(banks[0] == 8 && banks[1] == 9 && banks[2] == 10);
    if (scenario == 2) { *id = 0; return MEMORY_BANK_NO_FREE; }
    *id = 2;
    return MEMORY_BANK_OK;
}
static unsigned char get_object(unsigned char id, memory_bank_object_info_t* object) {
    (void)id; object->size = 600; return MEMORY_BANK_OK;
}
static unsigned char read_object(unsigned char id, unsigned int offset,
    unsigned char* buffer, unsigned int length, unsigned int* count) {
    (void)id; assert(offset == 0 && length == 256);
    memset(buffer, 0, length); *count = length; reads++; return MEMORY_BANK_OK;
}
static unsigned char release_object(unsigned char id) { (void)id; uploaded++; return MEMORY_BANK_OK; }

int main(int argc, char** argv) {
    unsigned char id = 0xFF;
    assert(argc == 2);
    os->input_poll = abort_after_read;
    os->file_open_read = open_file;
    os->file_close = close_file;
    os->mem_bank_alloc = alloc_bank;
    os->mem_bank_free = free_bank;
    os->mem_bank_file_read = read_bank;
    os->mem_bank_object_register = register_object;
    os->mem_bank_object_get = get_object;
    os->mem_bank_object_read = read_object;
    os->mem_bank_object_release = release_object;

    if (strcmp(argv[1], "routing") == 0) {
        test_routing();
    } else if (strcmp(argv[1], "resource") == 0) {
        assert(app_resource_load_file("TEST.BIN", &id) == APP_RESOURCE_ABORTED);
        assert(id == 0xFF && allocated == 1 && reads == 1 && closed == 1 && freed == 1);
    } else if (strcmp(argv[1], "complete") == 0 || strcmp(argv[1], "catalog-full") == 0) {
        scenario = strcmp(argv[1], "complete") == 0 ? 1 : 2;
        assert(app_resource_load_file("TEST.BIN", &id) ==
            (scenario == 1 ? APP_RESOURCE_OK : APP_RESOURCE_CATALOG_FULL));
        assert(allocated == 3 && closed == 1);
        if (scenario == 1) assert(id == 2 && freed == 0);
        else assert(id == 0xFF && freed == 3 && app_resource_bank_status() == MEMORY_BANK_NO_FREE);
    } else if (strcmp(argv[1], "display") == 0 || strcmp(argv[1], "display-stalled") == 0) {
        unsigned int i;
        if (strcmp(argv[1], "display-stalled") == 0) scenario = 3;
        for (i = 0; i < 11; i++) vera_registers[9 + i] = (unsigned char)(0x20 + i);
        for (i = 0; i < 512; i++) vera_palette[i] = (unsigned char)i;
        app_vera_save_display(&saved_display);
        app_vera_set_bitmap_mode(0x10000UL);
        assert(vera_registers[10] == 0x40 && vera_registers[11] == 0x40);
        assert(vera_registers[16] == 0 && vera_registers[19] == 0);
        memset(vera_palette, 0, sizeof(vera_palette));
        app_vera_restore_display(&saved_display);
        for (i = 0; i < 11; i++) assert(vera_registers[9 + i] == 0x20 + i);
        for (i = 0; i < 512; i++) assert(vera_palette[i] == (unsigned char)i);
        app_vera_set_text_mode();
        assert(vera_registers[9] == 0x11 && vera_registers[10] == 0x80 && vera_registers[11] == 0x40);
        assert(vera_registers[13] == 0x60 && vera_registers[14] == 0 && vera_registers[15] == 0x78);
        for (i = 16; i < 20; i++) assert(vera_registers[i] == 0);
        assert(vera_palette[0] == 0 && vera_palette[1] == 0);
        assert(vera_palette[30] == 0xBB && vera_palette[31] == 0x0B);
    } else {
        assert(strcmp(argv[1], "upload") == 0);
        assert(!app_vera_upload_object(1, 0x10000UL));
        assert(app_control_aborted() && reads == 1 && uploaded_bytes == 256);
        assert(uploaded == 0); /* An upload never releases the caller's object. */
    }
    puts("control tests passed");
    return 0;
}
