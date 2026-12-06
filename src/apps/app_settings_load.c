#include "app_settings.h"
#include "app_game_settings.h"
#include <string.h>
/* Startup-only, nonreentrant scratch. File callbacks never reenter settings.
 * Fixed scratch avoids software-stack indexing on constrained C compilers. */
static const app_settings_option* profile;
static unsigned int* current;
static unsigned char fields,bytes[APP_SETTINGS_PACKET_BYTES+1],mapping[APP_SETTINGS_MAX];
static unsigned char records,i,j,id;
static unsigned int value,mask;
static unsigned int layer(const char* path,unsigned char common) {
    mask=0;
    if(!app_settings_packet_open(bytes,app_settings_read(path,bytes,sizeof bytes),&records)) return 0;
    /* Validate every known value before publishing any part of this layer. */
    for(i=0;i<records;++i) {
        mapping[i]=255;value=app_settings_packet_get(bytes,i,&id);
        if(!id || (common && id>4)) continue;
        for(j=0;j<fields;++j) if(profile[j].id==id) {
            if(!app_settings_value_valid(profile+j,value)) return 0;
            mask|=1U<<j;mapping[i]=j;break;
        }
    }
    for(i=0;i<records;++i) if(mapping[i]!=255)
        current[mapping[i]]=app_settings_packet_get(bytes,i,&id);
    return mask;
}
unsigned char app_settings_load(const char* game,const app_settings_option* options,
    unsigned char count,unsigned int* values,unsigned int* own_mask,unsigned int* inherited) {
    static char path[APP_GAME_SETTINGS_PATH_BYTES];
    if(!count || count>APP_SETTINGS_MAX || !app_game_settings_path(path,game)) return 0;
    profile=options;fields=count;current=values;
    *own_mask=0;for(i=0;i<count;++i) values[i]=options[i].initial;
    app_game_settings_path(path,0);*own_mask=layer(path,1);
    if(inherited) memcpy(inherited,values,(unsigned int)count*sizeof *values);
    if(game) {app_game_settings_path(path,game);*own_mask=layer(path,0);}
    return 1;
}
