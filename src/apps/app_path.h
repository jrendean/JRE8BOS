#ifndef APP_PATH_H
#define APP_PATH_H

#include "app_common.h"

#define app_path_is_current_drive os->path_is_current_drive
#define app_path_strip_current_drive os->path_strip_current_drive
#define app_path_normalize os->path_normalize
#define app_path_split_dir_pattern os->path_split_dir_pattern
#define app_path_join os->path_join

#endif
