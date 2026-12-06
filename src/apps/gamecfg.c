#include "gamecfg.h"
#include "app_overlay.h"
static gamecfg_state state;
static const unsigned int exact[4]={CFG_CODE_BYTES,CFG_CODE_ENTRY,CFG_CODE_BSS,CFG_CODE_BSS_BYTES};
void transient_main(void) {
    const gamecfg_api* api;unsigned char operation,failed=0;
    for(;;) {
        api=(const gamecfg_api*)app_overlay_load("A:/OS/GAMECFG.OVL",APP_OVERLAY_GAMECFG,sizeof *api,exact);
        if(!api) {app_puts("GAMECFG: cannot load OS/GAMECFG.OVL\n");failed=1;break;}
        operation=api->run(&state);
        if(operation!=GAMECFG_WRITE) {if(operation==GAMECFG_ERROR) failed=1;break;}
        /* The engine has returned; FWRITE may now replace it safely. Both
         * the encoded packet and writer callback remain in fixed low RAM. */
        if(app_settings_write(state.path,state.packet,state.length)) app_puts("GAMECFG: saved\n");
        else {app_puts("GAMECFG: save error\n");failed=1;}
        state.display_only=1;
    }
    app_exit(failed);
}
