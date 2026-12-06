#ifndef GAMECFG_H
#define GAMECFG_H
#include "app_common.h"
#include "app_settings.h"
#include "app_game_settings.h"
enum { GAMECFG_DONE=0,GAMECFG_WRITE=1,GAMECFG_ERROR=2 };
/* All writer-visible state belongs to the fixed frontend below $4000. The
 * command/schema overlay returns before FWRITE replaces its code and BSS. */
typedef struct {
    char arguments[APP_INPUT_BUFFER];char* argv[APP_MAX_ARGS];
    char path[APP_GAME_SETTINGS_PATH_BYTES];
    unsigned char packet[APP_SETTINGS_PACKET_BYTES],length,display_only;
} gamecfg_state;
typedef struct {unsigned char (*run)(gamecfg_state*);} gamecfg_api;
#endif
