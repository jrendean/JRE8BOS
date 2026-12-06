#ifndef APP_GAME_SETTINGS_H
#define APP_GAME_SETTINGS_H
/* Four-byte compatibility facade. New game-defined options use app_settings.h.
 * BYTES and the optional app_game_settings_v1.c codec describe legacy format 1;
 * the loader also accepts current stable-ID records through the shared reader. */
#define APP_GAME_SETTINGS_BYTES 12
#define APP_GAME_SETTINGS_PATH_BYTES 22
enum { APP_GAME_MOUSE=0,APP_GAME_KEYS=1,APP_GAME_SNES=2,APP_GAME_INVERT_Y=3 };
typedef struct { unsigned char value[4]; } app_game_settings;
/* Relative mouse gain: quarters/count, 1..4. Digital speeds: pixels/step,
 * 1..12. Invert Y: 0/1. Game physics/timing are independent of these values. */
void app_game_settings_defaults(app_game_settings* settings);
unsigned char app_game_settings_valid(const app_game_settings* settings);
void app_game_settings_merge(app_game_settings* base,const app_game_settings* layer,unsigned char mask);
unsigned char app_game_settings_decode(app_game_settings* settings,unsigned char* mask,const unsigned char* bytes,unsigned int length);
void app_game_settings_encode(unsigned char* bytes,const app_game_settings* settings,unsigned char mask);
/* NULL selects A:/GAMES/J8GAME.CFG, otherwise a checked 1..8-character game ID.
 * Caller supplies APP_GAME_SETTINGS_PATH_BYTES bytes.
 * No current-directory dependence. J8GAME is reserved for shared defaults. */
unsigned char app_game_settings_path(char* path,const char* game);
/* Load code defaults, then shared defaults, then game-specific overrides.
 * Missing/invalid files retain the preceding valid layer. Returns 0 for a bad
 * game ID. own_mask describes only the final target's overrides. */
unsigned char app_game_settings_load(const char* game,app_game_settings* settings,unsigned char* own_mask);
/* Fixed frontends only: this loads existing OS/FWRITE.OVL over $4200-$7CFF.
 * Caller, callbacks and all live state must remain below $4000. GAMECFG is
 * the reference consumer; games can use it without linking another FAT stack. */
unsigned char app_game_settings_save(const char* game,const app_game_settings* settings,unsigned char mask);
#endif
