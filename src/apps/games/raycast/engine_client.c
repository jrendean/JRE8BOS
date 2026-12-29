#include "engine.h"
#include "app_common.h"
void* app_aux_overlay_load(const char*,unsigned char,unsigned int,const unsigned int*);
const rc_engine_api* rc_engine;
static unsigned char loaded;
const rc_menu_api* rc_menu;
unsigned char rc_engine_load(void) {
    if(loaded==1) return 1;
    loaded=0;
    rc_engine=(const rc_engine_api*)app_aux_overlay_load("A:/GAMES/RAYENG.OVL",RC_ENGINE_KIND,sizeof *rc_engine,0);
    if(!rc_engine || rc_engine->revision!=RC_ENGINE_REVISION) {
        return 0;
    }
    loaded=1;return 1;
}
unsigned char rc_menu_draw(unsigned char scene,unsigned char muted,rc_draw_text text) {
    if(loaded!=2) {
        loaded=0;rc_menu=(const rc_menu_api*)app_aux_overlay_load("A:/GAMES/RAYMENU.OVL",16,sizeof *rc_menu,0);
        if(!rc_menu || rc_menu->revision!=RC_ENGINE_REVISION) return 0;
        loaded=2;
    }
    rc_menu->draw(scene,muted,text);return 1;
}
