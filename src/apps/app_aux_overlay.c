/* The same checked loader, compiled for the reserved post-boot auxiliary
 * window. Ordinary app/bank overlays keep their existing addresses and ABI.
 * Stack-local native header decoding avoids BASIC's dedicated scratch area. */
#define APP_OVERLAY_BASE 0x1000U
#define APP_OVERLAY_LIMIT 0x2600U
#define APP_OVERLAY_VERSION 12
#define APP_OVERLAY_NO_INPUT_CAPTURE
#define APP_OVERLAY_NATIVE_HEADER
#define app_overlay_load app_aux_overlay_load
#include "app_overlay.c"
