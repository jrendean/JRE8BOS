#ifndef APP_MOD_UI_H
#define APP_MOD_UI_H
#include "app_mod.h"
/* VERA text only, through existing OS services. At most one changed field per
 * idle step; caller gives audio priority. Per-run state is startup-cleared BSS. */
void app_mod_ui_begin(void);
void app_mod_ui_request(void);
void app_mod_ui_controls(unsigned char paused,unsigned char volume);
void app_mod_ui_step(const app_mod_song* song);
void app_mod_ui_end(void);
#endif
