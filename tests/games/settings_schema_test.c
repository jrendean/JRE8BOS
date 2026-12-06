#include "app_common.h"
#include "app_settings.h"
#include "app_game_settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const app_settings_option profile[4]={{1,0,1,4,1},{16,0,0,65535U,1000},{17,2,0,2,1},{200,0,0,65535U,0}};
static unsigned int values[4],inherited[4],mask;
static unsigned char common[46],own[46],common_n,own_n,read_error,closed;
static unsigned char packet[46],copy[46],schema[APP_SETTINGS_SCHEMA_BYTES+1];
static app_settings_option decoded[APP_SETTINGS_MAX];
static app_settings_option full[APP_SETTINGS_MAX];
static unsigned int full_values[APP_SETTINGS_MAX];
static app_game_settings compatible;
#ifdef SETTINGS_SCHEMA_Z80_TEST
volatile unsigned int settings_schema_test_failure;
volatile unsigned char settings_schema_test_finished;
void settings_schema_test_stop(void){for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){settings_schema_test_failure=__LINE__;settings_schema_test_stop();}} while(0)
#endif
static fat_status_t open_read(const char* path,unsigned char* handle) {
    if(!strcmp(path,"A:/GAMES/J8GAME.CFG")) *handle=1;
    else {assert(!strcmp(path,"A:/GAMES/TEST.CFG"));*handle=2;}
    return FAT_OK;
}
static fat_status_t read_file(unsigned char handle,unsigned char* data,unsigned int n,unsigned int* count) {
    unsigned char length=handle==1?common_n:own_n;
    *count=length<n?length:n;memcpy(data,handle==1?common:own,*count);
    return read_error && handle==2?FAT_ERR_READ:FAT_OK;
}
static void close_file(unsigned char handle){assert(handle==1 || handle==2);++closed;}
static void checksum(unsigned char* p,unsigned int n) {
    unsigned int i;unsigned char c=0;for(i=0;i<n-1;++i)c^=p[i];p[n-1]=c;
}
static void legacy(void) {
    memcpy(common,"J8GS",4);common[4]=1;common[5]=12;common[6]=3;
    common[7]=2;common[8]=7;common[9]=5;common[10]=1;checksum(common,12);common_n=12;
}
static void schema_fixture(void) {
    memset(schema,0,sizeof schema);memcpy(schema,"J8SC",4);schema[4]=1;schema[5]=3;schema[6]=2;
    memcpy(schema+8,"TEST",4);
    schema[16]=16;schema[20]=255;schema[21]=255;schema[22]=232;schema[23]=3;
    memcpy(schema+24,"LEVEL",6);memcpy(schema+44,"Test unsigned setting",22);
    schema[144]=17;schema[145]=2;schema[148]=2;schema[150]=1;
    memcpy(schema+152,"MODE",5);memcpy(schema+172,"Test selection",15);
    memcpy(schema+208,"LOW",4);memcpy(schema+216,"MID",4);memcpy(schema+224,"HIGH",5);checksum(schema,273);
}
static void run(void) {
    unsigned char count,n,i,id,revision,byte_mask;
    os->file_open_read=open_read;os->file_read=read_file;os->file_close=close_file;
    values[0]=3;values[1]=65535U;values[2]=2;values[3]=123;
    n=app_settings_packet_encode(packet,3,profile,4,values,15);
    assert(n==21 && packet[4]==2 && packet[5]==21 && packet[7]==4);
    assert(packet[12]==255 && packet[13]==255);
    assert(app_settings_packet_open(packet,n,&count) && count==4);
    assert(app_settings_packet_get(packet,1,&id)==65535U && id==16);
    memcpy(copy,packet,n);
    for(i=0;i<n;++i){memcpy(packet,copy,n);packet[i]^=1;assert(!app_settings_packet_open(packet,n,&count));}
    memcpy(packet,copy,n);packet[11]=1;checksum(packet,n);assert(!app_settings_packet_open(packet,n,&count)); /* Duplicate ID. */
    memcpy(packet,copy,n);packet[8]=5;checksum(packet,n);assert(!app_settings_packet_open(packet,n,&count));
    assert(!app_settings_packet_open(copy,n-1,&count) && !app_settings_packet_open(copy,n+1,&count));
    assert(!app_settings_packet_encode(packet,0,profile,4,values,15));
    assert(!app_settings_packet_encode(packet,3,profile,4,values,16));
    legacy();memcpy(own,copy,n);own_n=n;
    assert(app_settings_load("TEST",profile,3,values,&mask,inherited));
    assert(values[0]==3 && values[1]==65535U && values[2]==2 && mask==7);
    assert(inherited[0]==2 && inherited[1]==1000 && inherited[2]==1); /* Unknown ID 200 ignored. */
    assert(app_game_settings_load("TEST",&compatible,&byte_mask) && byte_mask==1);
    assert(compatible.value[0]==3 && compatible.value[1]==7 && compatible.value[2]==5);
    full[0]=profile[2];full[1]=profile[0];full[2]=profile[1];
    assert(app_settings_load("TEST",full,3,values,&mask,0) && mask==7);
    assert(values[0]==2 && values[1]==3 && values[2]==65535U); /* Profile reordering cannot remap saved values. */
    own[15]=3;checksum(own,n); /* Invalid MODE after valid fields must reject all. */
    assert(app_settings_load("TEST",profile,3,values,&mask,0));
    assert(values[0]==2 && values[1]==1000 && values[2]==1 && !mask);
    own_n=app_settings_packet_encode(own,3,profile,3,values,0);assert(own_n==9);
    assert(app_settings_load("TEST",profile,3,values,&mask,0) && !mask && values[0]==2);
    memcpy(own,common,12);own_n=12;assert(app_settings_load("TEST",profile,3,values,&mask,0) && mask==1);
    common[10]=2;checksum(common,12);own_n=0;
    assert(app_settings_load("TEST",profile,3,values,&mask,0) && !mask && values[0]==1); /* Even unmasked legacy values validated. */
    legacy();values[0]=4;values[1]=4321;values[2]=2;
    common_n=app_settings_packet_encode(common,3,profile,3,values,7);
    assert(app_settings_load(0,profile,3,values,&mask,0) && mask==1 && values[0]==4 && values[1]==1000);
    legacy();memcpy(own,copy,n);own_n=n;read_error=1;closed=0;
    assert(app_settings_load("TEST",profile,3,values,&mask,0) && values[0]==2 && !mask && closed==2);read_error=0;
    assert(!app_settings_load("../TEST",profile,3,values,&mask,0));
    schema_fixture();assert(app_settings_schema_decode(schema,273,decoded,&count,&revision) && count==2 && revision==3);
    assert(decoded[0].maximum==65535U && decoded[0].initial==1000 && decoded[1].type==2);
    schema[144]=16;checksum(schema,273);assert(!app_settings_schema_decode(schema,273,decoded,&count,&revision));
    schema_fixture();memset(schema+24,'A',12);checksum(schema,273);assert(!app_settings_schema_decode(schema,273,decoded,&count,&revision));
    schema_fixture();schema[148]=8;checksum(schema,273);assert(!app_settings_schema_decode(schema,273,decoded,&count,&revision));
    schema_fixture();schema[150]=3;checksum(schema,273);assert(!app_settings_schema_decode(schema,273,decoded,&count,&revision));
    schema_fixture();schema[17]=1;checksum(schema,273);assert(!app_settings_schema_decode(schema,273,decoded,&count,&revision));
    schema_fixture();schema[4]=2;checksum(schema,273);assert(!app_settings_schema_decode(schema,273,decoded,&count,&revision));
    schema_fixture();assert(!app_settings_schema_decode(schema,274,decoded,&count,&revision));
    for(i=0;i<APP_SETTINGS_MAX;++i) {
        full[i].id=16+i;full[i].type=0;full[i].minimum=0;full[i].maximum=65535U;full[i].initial=0;full_values[i]=65535U-i;
    }
    n=app_settings_packet_encode(packet,1,full,APP_SETTINGS_MAX,full_values,0x0FFF);
    assert(n==45 && app_settings_packet_open(packet,n,&count) && count==12);
    assert(packet[42]==0xF4 && packet[43]==0xFF); /* Independent little-endian byte oracle. */
    assert(app_settings_packet_get(packet,11,&id)==65524U && id==27);
    schema_fixture();schema[6]=APP_SETTINGS_MAX;
    for(i=0;i<APP_SETTINGS_MAX;++i) {
        unsigned char* r=schema+16+(unsigned int)i*128;
        if(i) memcpy(r,schema+16,128);
        r[0]=16+i;r[13]='A'+i;
    }
    checksum(schema,APP_SETTINGS_SCHEMA_BYTES);
    assert(app_settings_schema_decode(schema,APP_SETTINGS_SCHEMA_BYTES,decoded,&count,&revision) && count==12);
}
#ifdef SETTINGS_SCHEMA_Z80_TEST
void system_main(void){run();settings_schema_test_finished=1;settings_schema_test_stop();}
#else
int main(void){run();puts("PASS: generic schemas, stable IDs, 16-bit values, legacy migration, atomic layers and read failures");return 0;}
#endif
