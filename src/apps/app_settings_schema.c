#include "app_settings.h"
#include "app_game_profiles.h"
#include <string.h>
static const app_settings_option shared[]=APP_SETTINGS_J8GAME_OPTIONS;
static const char* const names[4]=APP_GAME_SHARED_NAMES;
static unsigned int word(const unsigned char* p) {return (unsigned int)p[0]|((unsigned int)p[1]<<8);}
static unsigned char text(const unsigned char* p,unsigned char n,unsigned char required) {
    unsigned char i=0;
    if(required && !*p) return 0;
    while(i<n && p[i]) {if(p[i]<32 || p[i]>126) return 0;++i;}
    return i<n;
}
static unsigned char token(const unsigned char* p,unsigned char n) {
    unsigned char i;
    if(!text(p,n,1)) return 0;
    for(i=0;p[i];++i)
        if(!((p[i]>='A' && p[i]<='Z') || (i && p[i]>='0' && p[i]<='9') || (i && p[i]=='_'))) return 0;
    return 1;
}
unsigned char app_settings_schema_decode(const unsigned char* p,unsigned int length,
    app_settings_option* options,unsigned char* count,unsigned char* revision) {
    unsigned int at;unsigned char i,j,k,check=0;const unsigned char* record;app_settings_option* o;
    if(length<145 || length>APP_SETTINGS_SCHEMA_BYTES || memcmp(p,"J8SC",4) || p[4]!=1 || !p[5] ||
       !p[6] || p[6]>APP_SETTINGS_MAX || p[7] || length!=17+(unsigned int)p[6]*128) return 0;
    for(at=0;at<length;++at) check^=p[at];if(check) return 0;
    for(i=0;i<p[6];++i) {
        record=p+16+(unsigned int)i*128;o=options+i;
        o->id=record[0];o->type=record[1];o->minimum=word(record+2);o->maximum=word(record+4);o->initial=word(record+6);
        if(!o->id || (o->id>4 && o->id<16) || o->type>2 || o->minimum>o->maximum || !app_settings_value_valid(o,o->initial) ||
           !token(record+8,12) || !text(record+20,8,0) || !text(record+28,36,1)) return 0;
        for(j=0;j<i;++j) if(options[j].id==o->id || !strcmp((const char*)record+8,(const char*)p+24+(unsigned int)j*128)) return 0;
        if(o->type==APP_SETTINGS_BOOLEAN && (o->minimum || o->maximum!=1)) return 0;
        if(o->type==APP_SETTINGS_CHOICE) {
            if(o->minimum || o->maximum>7) return 0;
            for(j=0;j<=o->maximum;++j) {
                if(!token(record+64+j*8,8)) return 0;
                for(k=0;k<j;++k) if(!strcmp((const char*)record+64+j*8,(const char*)record+64+k*8)) return 0;
            }
        }
        if(o->id<=4) {
            const app_settings_option* expected=shared+o->id-1;
            if(o->type!=expected->type || o->minimum!=expected->minimum || o->maximum!=expected->maximum ||
               o->initial!=expected->initial || strcmp((const char*)record+8,names[o->id-1])) return 0;
        }
    }
    *count=p[6];*revision=p[5];return 1;
}
