#include "engine.h"
#include "app_common.h"
void* app_aux_overlay_load(const char*,unsigned char,unsigned int,const unsigned int*);
const rc_engine_api* rc_engine;
static unsigned char loaded;
typedef struct {unsigned int revision;void (*draw)(unsigned char,unsigned char,rc_draw_text);} menu_api;
static const menu_api* menu;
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
        loaded=0;menu=(const menu_api*)app_aux_overlay_load("A:/GAMES/RAYMENU.OVL",16,sizeof *menu,0);
        if(!menu || menu->revision!=RC_ENGINE_REVISION) return 0;
        loaded=2;
    }
    menu->draw(scene,muted,text);return 1;
}
