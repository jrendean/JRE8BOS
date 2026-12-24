#include "vi.h"
static unsigned char run(vi_state* state) {
    return app_editor_screen_run(state,vi_key,"i insert; Esc normal; /? find; u undo; yy/p; :w :q :e :bn",0);
}
const vi_api app_overlay_api={{app_overlay_store},run};
