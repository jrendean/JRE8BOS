#include "basic_io.h"
static void execute(basic* b) { basic_io_execute(b,basic_store_read); }
const basic_io_api app_overlay_api={execute};
