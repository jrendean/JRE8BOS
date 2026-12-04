#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_game_settings.h"
static const char* const names[4]={"MOUSE","KEYS","SNES","INVERTY"};
static char arguments[APP_INPUT_BUFFER];static char* argv[APP_MAX_ARGS];
static app_game_settings settings;
void transient_main(void) {
    int argc,i;unsigned char mask,field,value,failed=0;const char* game;
    argc=app_get_args(arguments,argv,APP_MAX_ARGS);
    if(argc<2) goto usage;
    game=app_strcmp(argv[1],"COMMON")?argv[1]:0;
    if(!app_game_settings_load(game,&settings,&mask)) goto usage;
    if(argc>2) {
        if(argc==3 && !app_strcmp(argv[2],"RESET")) mask=0;
        else {
            if(argc&1) goto usage;
            for(i=2;i<argc;i+=2) {
                for(field=0;field<4 && app_strcmp(argv[i],names[field]);++field) {}
                if(field==4 || !app_parse_number_u8_arg(argv[i+1],&value)) goto usage;
                settings.value[field]=value;if(!app_game_settings_valid(&settings)) goto usage;
                mask|=(unsigned char)(1<<field);
            }
        }
        if(!app_game_settings_save(game,&settings,mask)) {app_puts("GAMECFG: save error\n");failed=1;}
        else app_puts("GAMECFG: saved\n");
    }
    app_game_settings_load(game,&settings,&mask);
    for(field=0;field<4;++field) {app_puts(names[field]);app_putc('=');app_put_dec16(settings.value[field]);app_putc('\n');}
    app_exit(failed);return;
usage:
    app_puts("GAMECFG <game|COMMON> [RESET|field value ...]\nMOUSE 1..4; KEYS/SNES 1..12; INVERTY 0..1\n");app_exit(1);
}
