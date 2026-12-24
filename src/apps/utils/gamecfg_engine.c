#define APP_USES_COMMAND_KEYWORDS
#include "gamecfg.h"
#include <string.h>
static unsigned char schema[APP_SETTINGS_SCHEMA_BYTES+1],count,revision;
static app_settings_option options[APP_SETTINGS_MAX];
static unsigned int values[APP_SETTINGS_MAX],inherited[APP_SETTINGS_MAX],mask;
static const unsigned char* record(unsigned char i) {return schema+16+(unsigned int)i*128;}
static void listing(void) {
    unsigned char i,j;const unsigned char* p;
    for(i=0;i<count;++i) {
        p=record(i);app_puts((const char*)p+8);app_putc('=');app_put_dec16(values[i]);
        app_puts(" default=");app_put_dec16(options[i].initial);app_puts(" inherited=");app_put_dec16(inherited[i]);
        app_puts(mask&(1U<<i)?" saved\n":" inherited\n");
        app_puts("  ");app_put_dec16(options[i].minimum);app_puts("..");app_put_dec16(options[i].maximum);
        app_putc(' ');app_puts((const char*)p+20);app_puts(" - ");app_puts((const char*)p+28);app_putc('\n');
        if(options[i].type==APP_SETTINGS_CHOICE) {
            for(j=0;j<=options[i].maximum;++j) {app_put_dec16(j);app_putc('=');app_puts((const char*)p+64+j*8);app_putc(' ');}app_putc('\n');
        }
    }
}
static unsigned char run(gamecfg_state* s) {
    int argc,i;unsigned char field,j;unsigned int length,value;const char* game;char* dot;
    argc=app_get_args(s->arguments,s->argv,APP_MAX_ARGS);
    if(argc<2) goto usage;
    game=app_strcmp(s->argv[1],"COMMON")?s->argv[1]:0;
    if(!app_game_settings_path(s->path,game)) goto usage;
    dot=s->path;while(*dot!='.') ++dot;++dot;memcpy(dot,"GSC",3);
    length=app_settings_read(s->path,schema,sizeof schema);
    if(!app_settings_schema_decode(schema,length,options,&count,&revision)) goto schema_error;
    /* The file's identity must agree with the requested normalized basename. */
    for(j=0;j<8;++j) {
        unsigned char expected=(unsigned char)s->path[9+j];
        if(expected=='.') break;
        if(schema[8+j]!=expected) goto schema_error;
    }
    while(j<8) if(schema[8+j++]) goto schema_error;
    if(!game && count!=4) goto schema_error;
    if(!game) for(j=0;j<count;++j) if(options[j].id>4) goto schema_error;
    app_game_settings_path(s->path,game);
    if(!app_settings_load(game,options,count,values,&mask,inherited)) goto usage;
    if(s->display_only || argc==2 || (argc==3 && !app_strcmp(s->argv[2],"HELP"))) {listing();return GAMECFG_DONE;}
    if(argc==3 && !app_strcmp(s->argv[2],"RESET")) mask=0;
    else {
        if(argc&1) goto usage;
        for(i=2;i<argc;i+=2) {
            for(field=0;field<count && app_strcmp(s->argv[i],(const char*)record(field)+8);++field) {}
            if(field==count) goto usage;
            if(!app_parse_number_arg(s->argv[i+1],&value)) {
                if(options[field].type!=APP_SETTINGS_CHOICE) goto usage;
                for(j=0;j<=options[field].maximum && app_strcmp(s->argv[i+1],(const char*)record(field)+64+j*8);++j) {}
                if(j>options[field].maximum) goto usage;value=j;
            }
            if(!app_settings_value_valid(options+field,value)) goto usage;
            values[field]=value;mask|=1U<<field;
        }
    }
    s->length=app_settings_packet_encode(s->packet,revision,options,count,values,mask);
    return s->length?GAMECFG_WRITE:GAMECFG_ERROR;
schema_error:
    app_puts("GAMECFG: missing/invalid GAMES schema\n");return GAMECFG_ERROR;
usage:
    app_puts("GAMECFG <game|COMMON> [HELP|RESET|field value ...]\nValues/ranges/choices: GAMECFG <game>\n");return GAMECFG_ERROR;
}
const gamecfg_api app_overlay_api={run};
