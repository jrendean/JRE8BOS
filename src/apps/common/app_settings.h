#ifndef APP_SETTINGS_H
#define APP_SETTINGS_H
#define APP_SETTINGS_MAX 12
#define APP_SETTINGS_PACKET_BYTES (9+3*APP_SETTINGS_MAX)
#define APP_SETTINGS_SCHEMA_BYTES (17+128*APP_SETTINGS_MAX)
enum { APP_SETTINGS_INTEGER=0,APP_SETTINGS_BOOLEAN=1,APP_SETTINGS_CHOICE=2 };
typedef struct {
    unsigned char id,type;
    unsigned int minimum,maximum,initial;
} app_settings_option;
/* Stable IDs 1..4 are shared controls; 5..15 reserved; 16..255 game-local.
 * Numeric/boolean/choice values are unsigned 16-bit integers. No heap or
 * native structs on disk. Generated compact profiles omit all UI strings. */
unsigned char app_settings_packet_open(const unsigned char* data,unsigned int length,unsigned char* count);
/* Call only after successful open, with index < returned count. */
unsigned int app_settings_packet_get(const unsigned char* data,unsigned char index,unsigned char* id);
unsigned char app_settings_packet_encode(unsigned char* data,unsigned char revision,
    const app_settings_option* options,unsigned char count,const unsigned int* values,unsigned int mask);
unsigned char app_settings_value_valid(const app_settings_option* option,unsigned int value);
/* Decode a complete metadata sidecar. Caller discards outputs on failure. */
unsigned char app_settings_schema_decode(const unsigned char* data,unsigned int length,
    app_settings_option* options,unsigned char* count,unsigned char* revision);
/* Bounded OS read; returns bytes read or zero for missing/read failure.
 * Callers reserve an extra byte to reject overlong files, not just prefixes. */
unsigned int app_settings_read(const char* path,unsigned char* data,unsigned int capacity);
/* Defaults -> common IDs -> game overrides. Invalid layers are atomic no-ops;
 * unknown/removed IDs are ignored. own_mask is indexed by the supplied profile,
 * never by persistent ID. Optional inherited receives defaults+common values.
 * Startup-only, nonreentrant scratch; do not call from a file callback/IRQ. */
unsigned char app_settings_load(const char* game,const app_settings_option* options,
    unsigned char count,unsigned int* values,unsigned int* own_mask,unsigned int* inherited);
/* Fixed frontend only: path/data and this call must survive FWRITE at $4200. */
unsigned char app_settings_write(const char* path,const unsigned char* data,unsigned char length);
#endif
