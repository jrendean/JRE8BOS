#include "app_platform_adapter_host.h"

void app_platform_adapter_host_init(void) {
    input_adapter_init();
}

unsigned char app_platform_adapter_host_ready(void) {
    return input_adapter_ready();
}

unsigned char app_platform_adapter_host_read_data_line(void) {
    return input_adapter_read_data_line();
}

void app_platform_adapter_host_read_message(input_adapter_message_t* message) {
    input_adapter_read_message(message);
}
