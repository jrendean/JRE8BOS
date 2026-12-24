#include "app_settings.h"
#include <string.h>
unsigned char app_settings_packet_encode(unsigned char* p,unsigned char revision,
    const app_settings_option* options,unsigned char count,const unsigned int* values,unsigned int mask) {
    unsigned char i,j,at=8,n=0,check=0;
    if(!revision || !count || count>APP_SETTINGS_MAX || (mask>>count)) return 0;
    for(i=0;i<count;++i) {
        if(!options[i].id || (options[i].id>4 && options[i].id<16) || options[i].type>2 || options[i].minimum>options[i].maximum) return 0;
        for(j=0;j<i;++j) if(options[j].id==options[i].id) return 0;
    }
    memcpy(p,"J8GS",4);p[4]=2;p[6]=revision;
    for(i=0;i<count;++i) if(mask&(1U<<i)) {
        if(!app_settings_value_valid(options+i,values[i])) return 0;
        p[at++]=options[i].id;p[at++]=(unsigned char)values[i];p[at++]=(unsigned char)(values[i]>>8);++n;
    }
    p[5]=at+1;p[7]=n;
    for(i=0;i<at;++i) check^=p[i];p[at]=check;return at+1;
}
