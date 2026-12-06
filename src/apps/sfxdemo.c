#include "app_common.h"
#include "app_control.h"
#include "app_frame.h"
#include "app_psg_presets.h"
#include "app_game_profiles.h"
static app_psg_effect effect;
static const app_settings_option options[]=APP_SETTINGS_SFXDEMO_OPTIONS;
static unsigned int settings[APP_SETTINGS_SFXDEMO_COUNT],settings_mask;
void transient_main(void) {
    unsigned char id,pass,failed=0;
    app_puts("SFXDEMO: shared effects; Ctrl-C stops.\n");
    app_settings_load("SFXDEMO",options,APP_SETTINGS_SFXDEMO_COUNT,settings,&settings_mask,0);
    app_puts("PASSES=");app_put_dec16(settings[APP_SETTINGS_SFXDEMO_INDEX_PASSES]);app_puts(" EFFECT=");app_put_dec16(settings[APP_SETTINGS_SFXDEMO_INDEX_EFFECT]);app_putc('\n');
    app_psg_effect_init(&effect);
    /* Several passes leave ample time to test cancellation. No graphics,
     * interpreter or private driver implementation is required. */
    for(pass=0;pass<settings[APP_SETTINGS_SFXDEMO_INDEX_PASSES] && !failed;++pass) for(id=1;id<=3 && !failed;++id) {
        if(settings[APP_SETTINGS_SFXDEMO_INDEX_EFFECT] && settings[APP_SETTINGS_SFXDEMO_INDEX_EFFECT]!=id) continue;
        app_puts(id==1?"Rising pulse\n":id==2?"Noise hit\n":"Left then right ping\n");
        app_psg_effect_start(&effect,0,app_psg_preset(id),APP_PSG_PRESET_STEPS);
        while(effect.count) {
            if(app_frame_wait(4096u,app_control_poll_abort)!=APP_FRAME_OK) { failed=1; break; }
            app_psg_effect_tick(&effect,1);
        }
    }
    app_psg_effect_stop(&effect);
    app_puts(failed?"SFXDEMO stopped; channel muted\n":"SFXDEMO complete; channel muted\n");
    app_exit(failed?1:0);
}
