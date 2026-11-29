#include "app_common.h"
#include "app_control.h"
#include "app_vera_gfx.h"

unsigned char app_vera_upload_object(unsigned char object_id, unsigned long address) {
#if defined(_Z80)
    unsigned char buffer[256];
#else
    static unsigned char buffer[256];
#endif
    memory_bank_object_info_t object;
    unsigned int offset = 0;
    unsigned int count;
    unsigned int request;

    if (app_mem_bank_object_get(object_id, &object) != MEMORY_BANK_OK ||
        (object.size != 0 && (address > APP_VERA_VRAM_MAX ||
         ((unsigned long)object.size - 1UL) > (APP_VERA_VRAM_MAX - address)))) {
        return 0;
    }
    while (offset < object.size) {
        if (app_control_poll_abort()) {
            return 0;
        }
        request = (unsigned int)(object.size - offset);
        if (request > sizeof(buffer)) {
            request = sizeof(buffer);
        }
        if (app_mem_bank_object_read(object_id, offset, buffer, request, &count) != MEMORY_BANK_OK ||
            count == 0) {
            return 0;
        }
        app_vera_set_vram_addr(address, 0x10);
        app_vera_write_vram(buffer, count);
        offset = (unsigned int)(offset + count);
        address += count;
    }
    return 1;
}
