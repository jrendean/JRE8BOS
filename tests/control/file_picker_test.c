/* Filesystem-service fake plus the real path/wildcard helpers. This checks
 * page boundaries and failure ownership independently of the UI renderer. */
#include "app_file_picker.h"
#include "sys_util.h"
#include <string.h>
#include <stdio.h>
volatile unsigned int picker_test_failure;
volatile unsigned char picker_test_finished;
#define CHECK(c) do {if(!(c)){picker_test_failure=__LINE__;return;}}while(0)
static app_picker_model model;
static unsigned char open,folder,force_open,force_read;
static unsigned int entry_index,opened,closed;
static char selected[OS_PATH_MAX];
static unsigned char resolve(const char* path,char* out,unsigned int n,unsigned char cwd) {
    return sys_path_normalize(out,n,path[0]=='/'?"":(cwd?"HOME":""),path);
}
static unsigned char join(char* out,unsigned int n,const char* dir,const char* file) {
    unsigned int length=(unsigned int)(strlen(dir)+strlen(file)+(dir[0]?1:0));
    if(length>=n) return 0;
    strcpy(out,dir);if(dir[0]) strcat(out,"/");strcat(out,file);return 1;
}
static fat_status_t dir_open(const char* path) {
    if(open) picker_test_failure=__LINE__;
    if(force_open) return FAT_ERR_NOTFOUND;
    if(!strcmp(path,"/")) folder=0;
    else if(!strcmp(path,"/HOME")) folder=1;
    else if(!strcmp(path,"/SONGS")) folder=2;
    else if(!strcmp(path,"/EMPTY")) folder=3;
    else return FAT_ERR_NOTFOUND;
    entry_index=0;open=1;++opened;return FAT_OK;
}
static fat_status_t dir_read(os_file_info_t* e,unsigned char* found) {
    unsigned char number;
    memset(e,0,sizeof *e);*found=1;
    if(!open) picker_test_failure=__LINE__;
    if(force_read) return FAT_ERR_READ;
    if(!folder) {
        if(entry_index==0) {strcpy(e->filename,"SONGS");e->is_dir=1;}
        else if(entry_index==1) {strcpy(e->filename,"HOME");e->is_dir=1;}
        else if(entry_index==2) {strcpy(e->filename,"README.TXT");}
        else if(entry_index==3) {strcpy(e->filename,"HIDDEN.MOD");e->attributes=2;}
        else if(entry_index==4) {strcpy(e->filename,"VOLUME.MOD");e->attributes=8;}
        else if(entry_index==5) {strcpy(e->filename,"SYSTEM.MOD");e->attributes=4;}
        else if(entry_index==6) strcpy(e->filename,"ROOT.MOD");
        else *found=0;
    } else if(folder==1) {
        if(entry_index==0) strcpy(e->filename,".");
        else if(entry_index==1) strcpy(e->filename,"..");
        else if(entry_index==2) strcpy(e->filename,"NOTE.TXT");
        else *found=0;
    } else if(folder==2 && entry_index<28) {
        number=(unsigned char)entry_index;
        strcpy(e->filename,"F00.MOD");e->filename[1]+=(char)(number/10);e->filename[2]+=(char)(number%10);
    } else *found=0;
    ++entry_index;return FAT_OK;
}
static void dir_close(void) {if(!open) picker_test_failure=__LINE__;open=0;++closed;}
static void tests(void) {
    unsigned char result;
    os->path_resolve=resolve;os->path_join=join;os->wildcard_match=sys_wildcard_match;
    os->dir_open=dir_open;os->dir_read=dir_read;os->dir_close=dir_close;
    CHECK(app_picker_start(&model,"","*") && !strcmp(model.directory,"HOME"));
    CHECK(model.count==2 && !strcmp(model.entries[0].name,"..") && !open);
    CHECK(app_picker_parent(&model) && !model.directory[0]);
    CHECK(model.count==4); /* Two folders, TXT and MOD; no hidden/system/volume. */
    CHECK(app_picker_start(&model,"/","*.mod") && model.count==3);
    model.selected=2;strcpy(selected,"UNCHANGED");
    CHECK(app_picker_enter(&model,selected)==2 && !strcmp(selected,"/ROOT.MOD"));
    CHECK(!open);
    model.selected=0;CHECK(app_picker_enter(&model,selected)==1);
    CHECK(!strcmp(model.directory,"SONGS") && model.count==12 && model.more);
    CHECK(!strcmp(model.entries[0].name,"..") && !strcmp(model.entries[11].name,"F10.MOD"));
    model.offset=12;CHECK(app_picker_page(&model));
    CHECK(model.count==12 && model.more && !strcmp(model.entries[0].name,"F11.MOD"));
    model.selected=0;CHECK(app_picker_enter(&model,selected)==2 && !strcmp(selected,"/SONGS/F11.MOD"));
    model.offset=24;CHECK(app_picker_page(&model));
    CHECK(model.count==5 && !model.more && !strcmp(model.entries[4].name,"F27.MOD"));
    CHECK(app_picker_parent(&model) && !model.offset && !model.directory[0]);
    CHECK(app_picker_parent(&model) && !model.directory[0]); /* Root clamps. */
    CHECK(app_picker_start(&model,"/EMPTY","*.MOD") && model.count==1); /* Parent only. */
    CHECK(app_picker_start(&model,"/HOME","*.MOD") && model.count==1);
    model.all=1;CHECK(app_picker_page(&model) && model.count==2);
    force_read=1;CHECK(!app_picker_page(&model) && model.error==FAT_ERR_READ && !open && !model.count);
    force_read=0;force_open=1;
    CHECK(!app_picker_page(&model) && model.error==FAT_ERR_NOTFOUND && !open);
    force_open=0;CHECK(app_picker_parent(&model));
    strcpy(model.directory,"123456789012345678901234567890");
    model.count=1;model.selected=0;strcpy(model.entries[0].name,"LONG.MOD");model.entries[0].directory=0;
    strcpy(selected,"UNCHANGED");result=app_picker_enter(&model,selected);
    CHECK(!result && !strcmp(selected,"UNCHANGED") && model.error==FAT_ERR_FORMAT);
    CHECK(!app_picker_start(&model,"/","1234567890123"));
    CHECK(opened==closed && !open);
}
void picker_test_stop(void) {for(;;) {}}
#ifdef PICKER_Z80_TEST
void system_main(void) {tests();picker_test_finished=1;picker_test_stop();}
#else
int main(void) {tests();if(picker_test_failure) printf("FAIL picker line %u\n",picker_test_failure);else puts("PASS: picker model");return picker_test_failure?1:0;}
#endif
