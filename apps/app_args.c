#include "app_common.h"

int app_get_args(char* buffer, char* argv[], int max_args) {
    jre_strcopy(buffer, bdos_get_command_line(), APP_INPUT_BUFFER);
    return jre_tokenize(buffer, argv, max_args);
}
