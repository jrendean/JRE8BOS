#include "app_common.h"

void app_run_program(unsigned int address) {
    void (*program)(void) = (void (*)(void))address;

    program();
}
