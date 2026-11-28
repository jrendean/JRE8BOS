#include "app_frame.h"
#include "app_platform_vera.h"

unsigned char app_frame_wait(unsigned int budget, unsigned char (*checkpoint)(void)) {
    app_platform_vera_write_reg(7, 1);
    while (budget) {
        --budget;
        if (checkpoint && checkpoint()) return APP_FRAME_ABORTED;
        if (app_platform_vera_read_reg(7) & 1) return APP_FRAME_OK;
    }
    return APP_FRAME_TIMEOUT;
}
