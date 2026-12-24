#include "../src/frontend/desktop/settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s (Win32 error %lu)\n",__FILE__,__LINE__,#c,GetLastError());exit(1);} } while(0)
int main(int argc,char **argv)
{
    desktop_settings a,b; char root[1024],file[1024],base[MAX_PATH]; unsigned i;
    if(argc==6 && !strcmp(argv[1],"--build-image")) {
        FILE *image; long length;
        snprintf(file,sizeof file,"%s.ini",argv[3]); desktop_settings_load(&a,argv[2],file);
        snprintf(a.cpu[0].image,sizeof a.cpu[0].image,"%s",argv[3]);
        snprintf(a.cpu[0].stage0,sizeof a.cpu[0].stage0,"%s",argv[4]);
        snprintf(a.cpu[0].system,sizeof a.cpu[0].system,"%s",argv[5]);
        CHECK(desktop_build_image(NULL,&a,&a.cpu[0]));
        image=fopen(argv[3],"rb"); CHECK(image && fseek(image,0,SEEK_END)==0);
        length=ftell(image); CHECK(fclose(image)==0 && length==16*1024*1024);
        puts("PASS: native settings builder invokes PowerShell with selected stage files"); return 0;
    }
    GetCurrentDirectoryA(sizeof root,root);
    CHECK(GetTempFileNameA(root,"cfg",0,base));
    CHECK(DeleteFileA(base)); snprintf(file,sizeof file,"%s settings.ini",base);
    desktop_settings_load(&a,root,file);
    CHECK(a.selected==0 && a.cpu[0].mhz==10 && a.cpu[1].mhz==10);
    CHECK(a.cpu[0].vera_profile==1 && a.cpu[1].vera_profile==1);
    CHECK(!a.cpu[0].rtc_present && a.cpu[1].rtc_present);
    CHECK(!a.cpu[0].serial && !a.cpu[1].serial);
    CHECK(a.cpu[0].show_info && a.cpu[1].show_info);
    for(i=0;i<DESKTOP_CPU_COUNT;++i) {
        char expected[DESKTOP_PATH_CAPACITY];
        snprintf(expected,sizeof expected,"%s\\output\\emulator\\images\\%s\\sdcard.img",root,desktop_cpu_names[i]);
        CHECK(!strcmp(a.cpu[i].image,expected));
    }
    CHECK(WritePrivateProfileStringA("6502","SDImage","output/images/6502/sdcard.img",file));
    CHECK(WritePrivateProfileStringA("z80","SDImage","custom disk.img",file));
    desktop_settings_load(&b,root,file);
    CHECK(!strcmp(b.cpu[0].image,a.cpu[0].image));
    {
        char long_path[DESKTOP_PATH_CAPACITY*2],resolved[DESKTOP_PATH_CAPACITY];
        memset(long_path,'x',sizeof long_path); long_path[sizeof long_path-1]=0;
        strcpy(resolved,"old value");
        CHECK(!desktop_resolve_path(root,long_path,resolved) && !resolved[0]);
        CHECK(!desktop_resolve_path(root,"",resolved) && !resolved[0]);
        CHECK(!desktop_resolve_path(root,"bad\"path",resolved) && !resolved[0]);
        strcpy(resolved,"relative rom.bin");
        CHECK(desktop_resolve_path(root,resolved,resolved));
        CHECK(strstr(resolved,"relative rom.bin"));
        CHECK(WritePrivateProfileStringA("6502","ROM",long_path,file));
        desktop_settings_load(&b,root,file);
        CHECK(!b.cpu[0].rom[0] && !strcmp(b.cpu[0].image,a.cpu[0].image));
    }
    {
        char expected[DESKTOP_PATH_CAPACITY];
        snprintf(expected,sizeof expected,"%s\\custom disk.img",root);
        CHECK(!strcmp(b.cpu[1].image,expected));
    }
    for(i=0;i<DESKTOP_SPEED_COUNT;++i) CHECK(desktop_speed_valid(desktop_speeds[i]));
    CHECK(!desktop_speed_valid(0) && !desktop_speed_valid(3) && !desktop_speed_valid(11));
    a.selected=1; a.cpu[0].mhz=8; a.cpu[1].mhz=20; a.cpu[0].serial=true;
    a.cpu[0].turbo=true; a.cpu[1].muted=true; a.cpu[1].keyboard_port=4;
    a.cpu[1].show_info=false;
    a.cpu[0].vera_profile=0;
    a.cpu[0].rtc_present=true;a.cpu[1].rtc_present=false;
    a.cpu[0].bindings.keys[0]='F'; a.cpu[0].bindings.buttons[0]=2; a.cpu[0].bindings.buttons[1]=1;
    a.cpu[1].bindings.keys[0]='G';
    snprintf(a.cpu[0].rom,sizeof a.cpu[0].rom,"%s\\custom rom.bin",root);
    snprintf(a.cpu[1].stage0,sizeof a.cpu[1].stage0,"%s\\selected stage zero.bin",root);
    snprintf(a.cpu[0].firmware,sizeof a.cpu[0].firmware,"%s\\adapter firmware.bin",root);
    CHECK(desktop_settings_save(&a)); desktop_settings_load(&b,root,file);
    CHECK(b.selected==1 && b.cpu[0].mhz==8 && b.cpu[1].mhz==20);
    CHECK(b.cpu[0].serial && !b.cpu[1].serial && b.cpu[0].turbo && b.cpu[1].muted && b.cpu[1].keyboard_port==4);
    CHECK(b.cpu[0].show_info && !b.cpu[1].show_info);
    CHECK(b.cpu[0].vera_profile==0 && b.cpu[1].vera_profile==1);
    CHECK(b.cpu[0].rtc_present && !b.cpu[1].rtc_present);
    CHECK(b.cpu[0].bindings.keys[0]=='F' && b.cpu[0].bindings.buttons[0]==2 && b.cpu[0].bindings.buttons[1]==1);
    CHECK(b.cpu[1].bindings.keys[0]=='G');
    {
        desktop_settings invalid=b;
        invalid.cpu[0].bindings.keys[0]=invalid.cpu[0].bindings.keys[1];
        CHECK(!desktop_settings_save(&invalid)); desktop_settings_load(&a,root,file);
        CHECK(a.cpu[0].bindings.keys[0]=='F');
    }
    CHECK(!strcmp(b.cpu[0].rom,a.cpu[0].rom) && !strcmp(b.cpu[1].stage0,a.cpu[1].stage0));
    CHECK(strcmp(b.cpu[0].stage0,b.cpu[1].stage0));
    CHECK(!strcmp(a.cpu[0].firmware,b.cpu[0].firmware) && !b.cpu[1].firmware[0]);
    b.cpu[0].mhz=12; CHECK(desktop_settings_save(&b)); desktop_settings_load(&a,root,file);
    CHECK(a.cpu[0].mhz==12 && a.cpu[1].mhz==20 && a.selected==1);
    CHECK(WritePrivateProfileStringA("6502","MHz","invalid",file));
    CHECK(WritePrivateProfileStringA("z80","MHz","7",file));
    CHECK(WritePrivateProfileStringA("6502","VeraProfile","99",file));
    CHECK(WritePrivateProfileStringA("z80","KeyboardPort","99",file));
    CHECK(WritePrivateProfileStringA("6502","ROM","relative rom.bin",file));
    CHECK(WritePrivateProfileStringA("6502","PadKeyB","256",file));
    desktop_settings_load(&a,root,file);
    CHECK(a.cpu[0].mhz==10 && a.cpu[1].mhz==10 && a.cpu[1].keyboard_port==0);
    CHECK(a.cpu[0].vera_profile==1 && a.cpu[1].vera_profile==1);
    CHECK(a.cpu[0].bindings.keys[0]=='Z' && a.cpu[1].bindings.keys[0]=='G');
    snprintf(base,sizeof base,"%s\\relative rom.bin",root); CHECK(!strcmp(a.cpu[0].rom,base));
    CHECK(DeleteFileA(file));
    puts("PASS: per-CPU settings persistence, 10 MHz/hidden serial defaults, supported clocks, paths with spaces and invalid-value recovery");
    return 0;
}
