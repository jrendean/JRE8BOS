#ifndef APP_PLATFORM_ADAPTER_HOST_H
#define APP_PLATFORM_ADAPTER_HOST_H

#include "driver_input_adapter.h"

void app_platform_adapter_host_init(void);
unsigned char app_platform_adapter_host_ready(void);
unsigned char app_platform_adapter_host_read_data_line(void);
void app_platform_adapter_host_read_message(input_adapter_message_t* message);

#endif
