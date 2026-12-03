#include "app_frame.h"
#include "app_platform_vera.h"

/* Consume a latched frame, including one reached during the caller's work.
 * Unlike app_frame_wait, do not discard that deadline on entry. */
unsigned char app_frame_next(unsigned int budget,unsigned char (*checkpoint)(void)) {
    while(budget--) {
        if(app_platform_vera_read_reg(7)&1) {
            app_platform_vera_write_reg(7,1);
            return APP_FRAME_OK;
        }
        if(checkpoint && checkpoint()) return APP_FRAME_ABORTED;
    }
    return APP_FRAME_TIMEOUT;
}
