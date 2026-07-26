#ifndef APP_PATH_H
#define APP_PATH_H

unsigned char app_path_is_current_drive(const char* path);
const char* app_path_strip_current_drive(const char* path);
unsigned char app_path_normalize(const char* path, char* out, unsigned int out_max);
unsigned char app_path_split_dir_pattern(const char* arg,
                                         char* dirname,
                                         unsigned int dirname_max,
                                         char* pattern,
                                         unsigned int pattern_max);
unsigned char app_path_join(char* dst,
                            unsigned int max_len,
                            const char* dir,
                            const char* file);

#endif
