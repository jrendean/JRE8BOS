#ifndef JRE8EMU_DESKTOP_SETTINGS_H
#define JRE8EMU_DESKTOP_SETTINGS_H
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>
#include "jre8emu/bindings.h"
#define DESKTOP_PATH_CAPACITY 1024
enum { DESKTOP_CPU_COUNT=2,DESKTOP_SPEED_COUNT=8 };
extern const unsigned desktop_speeds[DESKTOP_SPEED_COUNT];
extern const char *const desktop_cpu_names[DESKTOP_CPU_COUNT];
typedef struct {
    unsigned mhz,keyboard_port,vera_profile;
    emu_pad_bindings bindings;
    bool serial,turbo,muted,show_info,rtc_present;
    char rom[DESKTOP_PATH_CAPACITY],image[DESKTOP_PATH_CAPACITY];
    char stage0[DESKTOP_PATH_CAPACITY],system[DESKTOP_PATH_CAPACITY],staged[DESKTOP_PATH_CAPACITY];
    char firmware[DESKTOP_PATH_CAPACITY];
} desktop_profile;
typedef struct {
    desktop_profile cpu[DESKTOP_CPU_COUNT];
    unsigned selected;
    char root[DESKTOP_PATH_CAPACITY],file[DESKTOP_PATH_CAPACITY];
} desktop_settings;
bool desktop_speed_valid(unsigned mhz);
/* Resolve without truncation; failure clears output, including with aliased input. */
bool desktop_resolve_path(const char *root,const char *value,char *path);
void desktop_settings_load(desktop_settings *settings,const char *root,const char *file);
bool desktop_settings_save(const desktop_settings *settings);
bool desktop_build_image(HWND owner,const desktop_settings *settings,const desktop_profile *profile);
/* Returns a draft on Apply; the caller validates and restarts before saving it. */
bool desktop_settings_dialog(HWND owner,const desktop_settings *settings,unsigned cpu,desktop_profile *draft);
bool desktop_bindings_dialog(HWND owner,emu_pad_bindings *bindings);
#endif
