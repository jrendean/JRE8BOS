#include "app_settings.h"
unsigned char app_settings_value_valid(const app_settings_option* option,unsigned int value) {
    return value>=option->minimum && value<=option->maximum;
}
