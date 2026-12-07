#include "edit.h"
static unsigned char run(app_editor_state* s) {
    s->insert=1;
    return app_editor_screen_run(s,edit_key,"EDIT","^=Ctrl  ^S Save  ^O Open  ^Q Quit  F10 Menu",edit_paint);
}
const app_editor_api app_overlay_api={{app_overlay_store},run,app_editor_adopt,app_editor_close};
