#include "basic_io.h"
static void execute(basic* b) {
    b->host.create=basic_store_create; b->host.release=basic_store_release;
    b->host.read=basic_store_read; b->host.write=basic_store_write;
    basic_io_execute(b,basic_store_read);
}
const basic_io_api app_overlay_api={execute};
