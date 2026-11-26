#include "basic_io.h"
#include "basic_string.h"
static void execute(basic* b) {
    b->host.create=basic_store_create; b->host.release=basic_store_release;
    b->host.read=basic_store_read; b->host.write=basic_store_write;
#ifdef BASIC_MEMORY_MODULE
    basic_memory_execute(b);
#elif defined(BASIC_STRING_MODULE)
    basic_string_execute(b);
#else
    basic_io_execute(b,basic_store_read);
#endif
}
const basic_io_api app_overlay_api={execute};
