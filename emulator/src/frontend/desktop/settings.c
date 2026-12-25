#define WIN32_LEAN_AND_MEAN
#include "settings.h"
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const unsigned desktop_speeds[]={1,2,4,8,10,12,16,20};
const char *const desktop_cpu_names[]={"6502","z80"};
bool desktop_speed_valid(unsigned mhz)
{
    unsigned i; for(i=0;i<DESKTOP_SPEED_COUNT;++i) if(mhz==desktop_speeds[i]) return true;
    return false;
}
bool desktop_resolve_path(const char *root,const char *value,char *path)
{
    char joined[DESKTOP_PATH_CAPACITY*2],resolved[DESKTOP_PATH_CAPACITY];
    DWORD length; int written; bool empty=!value[0];
    /* Relative configuration paths resolve against the repository root. */
    if(value[0]=='\\' || value[0]=='/' || (strlen(value)>1 && value[1]==':')) written=snprintf(joined,sizeof joined,"%s",value);
    else written=snprintf(joined,sizeof joined,"%s/%s",root,value);
    if(written<0 || (size_t)written>=sizeof joined || strchr(joined,'"')) { path[0]=0; return false; }
    length=GetFullPathNameA(joined,sizeof resolved,resolved,NULL);
    path[0]=0;
    if(empty || !length || length>=sizeof resolved) return false;
    memcpy(path,resolved,length+1); return true;
}
static void get_path(const desktop_settings *s,const char *section,const char *key,const char *fallback,char *path)
{
    char value[DESKTOP_PATH_CAPACITY]; DWORD length;
    length=GetPrivateProfileStringA(section,key,fallback,value,sizeof value,s->file);
    if(length==sizeof value-1) { path[0]=0; return; }
    if(!value[0]) snprintf(value,sizeof value,"%s",fallback);
    (void)desktop_resolve_path(s->root,value,path);
}
void desktop_settings_load(desktop_settings *s,const char *root,const char *file)
{
    unsigned i; char fallback[DESKTOP_PATH_CAPACITY];
    memset(s,0,sizeof *s);
    if(!desktop_resolve_path(".",root,s->root) || !desktop_resolve_path(".",file,s->file)) return;
    s->selected=GetPrivateProfileIntA("desktop","SelectedCPU",0,s->file)==1?1:0;
    for(i=0;i<DESKTOP_CPU_COUNT;++i) {
        desktop_profile *p=&s->cpu[i]; const char *section=desktop_cpu_names[i];
        unsigned binding; emu_pad_bindings_default(&p->bindings);
        for(binding=0;binding<EMU_PAD_BUTTONS;++binding) {
            char key[40];
            snprintf(key,sizeof key,"PadKey%s",emu_pad_names[binding]);
            p->bindings.keys[binding]=GetPrivateProfileIntA(section,key,p->bindings.keys[binding],s->file);
            snprintf(key,sizeof key,"PadButton%s",emu_pad_names[binding]);
            p->bindings.buttons[binding]=GetPrivateProfileIntA(section,key,p->bindings.buttons[binding],s->file);
        }
        if(!emu_pad_bindings_valid(&p->bindings)) emu_pad_bindings_default(&p->bindings);
        p->mhz=GetPrivateProfileIntA(section,"MHz",10,s->file);
        if(!desktop_speed_valid(p->mhz)) p->mhz=10;
        p->vera_profile=GetPrivateProfileIntA(section,"VeraProfile",i==1?2:1,s->file);
        if(p->vera_profile>2) p->vera_profile=i==1?2:1;
        p->rtc_present=GetPrivateProfileIntA(section,"RTCPresent",i==1,s->file)!=0;
        p->serial=GetPrivateProfileIntA(section,"ShowSerial",0,s->file)!=0;
        p->show_info=GetPrivateProfileIntA(section,"ShowInformation",1,s->file)!=0;
        p->turbo=GetPrivateProfileIntA(section,"Turbo",0,s->file)!=0;
        p->muted=GetPrivateProfileIntA(section,"Muted",0,s->file)!=0;
        p->keyboard_port=GetPrivateProfileIntA(section,"KeyboardPort",0,s->file);
        if(p->keyboard_port>4) p->keyboard_port=0;
        snprintf(fallback,sizeof fallback,"output/rom/%s/rom_burn.bin",section); get_path(s,section,"ROM",fallback,p->rom);
        snprintf(fallback,sizeof fallback,"output/emulator/images/%s/sdcard.img",section); get_path(s,section,"SDImage",fallback,p->image);
        /* Migrate only the former managed default. Custom SD image paths are
         * user choices and must survive output-folder organization unchanged. */
        {
            char legacy[DESKTOP_PATH_CAPACITY*2];
            snprintf(legacy,sizeof legacy,"%s/output/images/%s/sdcard.img",s->root,section);
            (void)desktop_resolve_path(s->root,legacy,fallback);
            if(!_stricmp(p->image,fallback)) {
                snprintf(legacy,sizeof legacy,"%s/output/emulator/images/%s/sdcard.img",s->root,section);
                (void)desktop_resolve_path(s->root,legacy,p->image);
            }
        }
        snprintf(fallback,sizeof fallback,"output/sd/%s/STAGE0.BIN",section); get_path(s,section,"Stage0",fallback,p->stage0);
        snprintf(fallback,sizeof fallback,"output/sd/%s/SYSTEM.BIN",section); get_path(s,section,"System",fallback,p->system);
        snprintf(fallback,sizeof fallback,"output/sd/%s",section); get_path(s,section,"StagedFolder",fallback,p->staged);
        get_path(s,section,"AdapterFirmware","",p->firmware);
    }
}
static bool put_number(const char *file,const char *section,const char *key,unsigned value)
{
    char text[32]; snprintf(text,sizeof text,"%u",value);
    return WritePrivateProfileStringA(section,key,text,file)!=0;
}
bool desktop_settings_save(const desktop_settings *s)
{
    char directory[DESKTOP_PATH_CAPACITY],temp[DESKTOP_PATH_CAPACITY]; char *slash;
    unsigned i; bool ok=true;
    if(!s->file[0]) return false;
    snprintf(directory,sizeof directory,"%s",s->file);
    slash=strrchr(directory,'\\'); if(!slash) slash=strrchr(directory,'/');
    if(!slash) return false;
    *slash=0;
    if(!GetTempFileNameA(directory,"jre",0,temp)) return false;
    ok=put_number(temp,"desktop","SelectedCPU",s->selected);
    for(i=0;i<DESKTOP_CPU_COUNT;++i) {
        const desktop_profile *p=&s->cpu[i]; const char *section=desktop_cpu_names[i];
        unsigned binding;
        if(!emu_pad_bindings_valid(&p->bindings)) { ok=false; break; }
        for(binding=0;binding<EMU_PAD_BUTTONS;++binding) {
            char key[40];
            snprintf(key,sizeof key,"PadKey%s",emu_pad_names[binding]);
            ok=put_number(temp,section,key,p->bindings.keys[binding])&&ok;
            snprintf(key,sizeof key,"PadButton%s",emu_pad_names[binding]);
            ok=put_number(temp,section,key,p->bindings.buttons[binding])&&ok;
        }
        ok=put_number(temp,section,"MHz",p->mhz)&&ok;
        if(p->vera_profile>2) { ok=false; break; }
        ok=put_number(temp,section,"VeraProfile",p->vera_profile)&&ok;
        ok=put_number(temp,section,"RTCPresent",p->rtc_present)&&ok;
        ok=put_number(temp,section,"ShowSerial",p->serial)&&ok;
        ok=put_number(temp,section,"ShowInformation",p->show_info)&&ok;
        ok=put_number(temp,section,"Turbo",p->turbo)&&ok;
        ok=put_number(temp,section,"Muted",p->muted)&&ok;
        ok=put_number(temp,section,"KeyboardPort",p->keyboard_port)&&ok;
        ok=WritePrivateProfileStringA(section,"ROM",p->rom,temp)&&ok;
        ok=WritePrivateProfileStringA(section,"SDImage",p->image,temp)&&ok;
        ok=WritePrivateProfileStringA(section,"Stage0",p->stage0,temp)&&ok;
        ok=WritePrivateProfileStringA(section,"System",p->system,temp)&&ok;
        ok=WritePrivateProfileStringA(section,"StagedFolder",p->staged,temp)&&ok;
        ok=WritePrivateProfileStringA(section,"AdapterFirmware",p->firmware,temp)&&ok;
    }
    /* Microsoft documents zero on a successful cache flush too. Do not treat
     * that ambiguous return as a failed settings write. Flush the actual file
     * handle before publication; references: emulator/docs/DEVICE_REFERENCES.md. */
    (void)WritePrivateProfileStringA(NULL,NULL,NULL,temp);
    if(ok) {
        HANDLE file=CreateFileA(temp,GENERIC_WRITE,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE) ok=false;
        else { if(!FlushFileBuffers(file)) ok=false; if(!CloseHandle(file)) ok=false; }
    }
    if(ok) ok=MoveFileExA(temp,s->file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok) DeleteFileA(temp);
    return ok;
}
bool desktop_build_image(HWND owner,const desktop_settings *s,const desktop_profile *p)
{
    STARTUPINFOA startup; PROCESS_INFORMATION process; DWORD status;
    char command[DESKTOP_PATH_CAPACITY*8],error[512];
    /* -File arguments are literal paths, not PowerShell source text. Windows
     * filenames cannot contain quote characters. No shell command evaluation. */
    /* Append /. to the directory: even a drive root must not leave a trailing
     * backslash escaping its closing command-line quote. */
    snprintf(command,sizeof command,"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"%s/scripts/build/create_sd_image.ps1\" -Source \"%s/.\" -Destination \"%s\" -Stage0 \"%s\" -System \"%s\"",
        s->root,p->staged,p->image,p->stage0,p->system);
    memset(&startup,0,sizeof startup); memset(&process,0,sizeof process); startup.cb=sizeof startup;
    if(GetFileAttributesA(p->image)!=INVALID_FILE_ATTRIBUTES) {
        MessageBoxA(owner,"Choose a new SD image filename. Existing images are preserved.","Build SD image",MB_OK|MB_ICONERROR); return false;
    }
    if(!CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,s->root,&startup,&process)) {
        MessageBoxA(owner,"Cannot start Windows PowerShell to build the SD image.","Build SD image",MB_OK|MB_ICONERROR); return false;
    }
    SetCursor(LoadCursor(NULL,IDC_WAIT));
    status=WaitForSingleObject(process.hProcess,60000);
    if(status!=WAIT_OBJECT_0) { TerminateProcess(process.hProcess,1); WaitForSingleObject(process.hProcess,5000); status=1; }
    else GetExitCodeProcess(process.hProcess,&status);
    CloseHandle(process.hThread); CloseHandle(process.hProcess); SetCursor(LoadCursor(NULL,IDC_ARROW));
    if(status) {
        snprintf(error,sizeof error,"Image generation failed (exit %lu). Check the staged folder and STAGE0/SYSTEM files. The source files were not modified.",(unsigned long)status);
        MessageBoxA(owner,error,"Build SD image",MB_OK|MB_ICONERROR); return false;
    }
    return true;
}
enum { FIELD_ROM=200,FIELD_IMAGE,FIELD_STAGE0,FIELD_SYSTEM,FIELD_STAGED,BROWSE_BASE=300,BUILD_IMAGE=400 };
typedef struct {
    const desktop_settings *settings; unsigned cpu; desktop_profile draft;
    HWND fields[6],speed,serial,vera,rtc; bool done,applied,built;
    desktop_profile built_profile;
} settings_dialog;
static bool pick_file(HWND owner,char *path,bool save)
{
    OPENFILENAMEA file; memset(&file,0,sizeof file); file.lStructSize=sizeof file;
    file.hwndOwner=owner; file.lpstrFile=path; file.nMaxFile=DESKTOP_PATH_CAPACITY;
    file.lpstrFilter="Emulator files\0*.bin;*.img;*.rom\0All files\0*.*\0\0";
    file.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?0:OFN_FILEMUSTEXIST);
    return (save?GetSaveFileNameA(&file):GetOpenFileNameA(&file))!=0;
}
static bool read_fields(settings_dialog *d)
{
    char *paths[]={d->draft.rom,d->draft.image,d->draft.stage0,d->draft.system,d->draft.staged,d->draft.firmware}; unsigned i;
    for(i=0;i<6;++i) {
        char value[DESKTOP_PATH_CAPACITY]; size_t length;
        GetWindowTextA(d->fields[i],value,sizeof value);
        if(i==5 && !value[0]) { paths[i][0]=0; continue; }
        if(!desktop_resolve_path(d->settings->root,value,paths[i])) {
            MessageBoxA(d->fields[i],"A path is empty, too long or contains an invalid quote. Correct it before applying.","Settings",MB_OK|MB_ICONERROR);
            return false;
        }
        length=strlen(paths[i]);
        if(i==4 && length>3 && (paths[i][length-1]=='\\' || paths[i][length-1]=='/')) paths[i][length-1]=0;
    }
    i=(unsigned)SendMessageA(d->speed,CB_GETCURSEL,0,0);
    d->draft.mhz=i<DESKTOP_SPEED_COUNT?desktop_speeds[i]:10;
    d->draft.serial=SendMessageA(d->serial,BM_GETCHECK,0,0)==BST_CHECKED;
    i=(unsigned)SendMessageA(d->vera,CB_GETCURSEL,0,0);
    d->draft.vera_profile=i<=2?i:d->cpu==1?2:1;
    d->draft.rtc_present=SendMessageA(d->rtc,BM_GETCHECK,0,0)==BST_CHECKED;
    return true;
}
static LRESULT CALLBACK settings_proc(HWND window,UINT message,WPARAM wp,LPARAM lp)
{
    settings_dialog *d=(settings_dialog *)GetWindowLongPtrA(window,GWLP_USERDATA);
    if(message==WM_NCCREATE) { SetWindowLongPtrA(window,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTA *)lp)->lpCreateParams); return TRUE; }
    if(message==WM_CLOSE) { d->done=true; return 0; }
    if(message==WM_CTLCOLORSTATIC || message==WM_CTLCOLORBTN) {
        SetTextColor((HDC)wp,GetSysColor(COLOR_BTNTEXT)); SetBkColor((HDC)wp,GetSysColor(COLOR_BTNFACE));
        return (LRESULT)(INT_PTR)GetSysColorBrush(COLOR_BTNFACE);
    }
    if(message==WM_COMMAND) {
        unsigned id=LOWORD(wp);
        if(id==IDCANCEL) d->done=true;
        if(id>=BROWSE_BASE && id<BROWSE_BASE+6) {
            char path[DESKTOP_PATH_CAPACITY]; unsigned field=id-BROWSE_BASE;
            GetWindowTextA(d->fields[field],path,sizeof path);
            if(pick_file(window,path,false)) SetWindowTextA(d->fields[field],path);
        }
        if(id==BUILD_IMAGE) {
            char path[DESKTOP_PATH_CAPACITY]=""; if(!read_fields(d)) return 0;
            if(pick_file(window,path,true)) {
                snprintf(d->draft.image,sizeof d->draft.image,"%s",path);
                if(desktop_build_image(window,d->settings,&d->draft)) { SetWindowTextA(d->fields[1],path); d->built=true; d->built_profile=d->draft; }
            }
        }
        if(id==IDOK) {
            const desktop_profile *old=&d->settings->cpu[d->cpu]; if(!read_fields(d)) return 0;
            bool built=d->built && !strcmp(d->built_profile.stage0,d->draft.stage0) &&
                !strcmp(d->built_profile.system,d->draft.system) && !strcmp(d->built_profile.staged,d->draft.staged) &&
                !strcmp(d->built_profile.image,d->draft.image);
            if(!built && (strcmp(old->stage0,d->draft.stage0) || strcmp(old->system,d->draft.system) || strcmp(old->staged,d->draft.staged)))
                MessageBoxA(window,"Build a new SD image to use the changed stage files, then apply. The guest loads STAGE0 and SYSTEM from that image.","Stage files",MB_OK|MB_ICONINFORMATION);
            else { d->applied=true; d->done=true; }
        }
        return 0;
    }
    return DefWindowProcA(window,message,wp,lp);
}
static BOOL CALLBACK settings_font(HWND child,LPARAM font)
{ SendMessageA(child,WM_SETFONT,(WPARAM)font,FALSE); return TRUE; }
bool desktop_settings_dialog(HWND owner,const desktop_settings *s,unsigned cpu,desktop_profile *draft)
{
    settings_dialog d; WNDCLASSA cls; HWND window; MSG message; unsigned i; char title[80];
    const char *labels[]={"ROM file (32 KiB)","SD image","STAGE0.BIN file","SYSTEM.BIN file","Staged SD folder (apps/assets)","ATtiny firmware (optional; leave blank for packet input)"};
    const char *paths[]={draft->rom,draft->image,draft->stage0,draft->system,draft->staged,draft->firmware};
    memset(&d,0,sizeof d); d.settings=s; d.cpu=cpu; d.draft=*draft;
    memset(&cls,0,sizeof cls); cls.lpfnWndProc=settings_proc; cls.hInstance=GetModuleHandleA(NULL);
    cls.hCursor=LoadCursor(NULL,IDC_ARROW); cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); cls.lpszClassName="JRE8BOSSettings";
    RegisterClassA(&cls);
    snprintf(title,sizeof title,"JRE8BOS settings | %s",desktop_cpu_names[cpu]);
    window=CreateWindowExA(WS_EX_DLGMODALFRAME,cls.lpszClassName,title,WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,750,562,owner,NULL,cls.hInstance,&d);
    if(!window) return false;
    for(i=0;i<6;++i) {
        int y=14+(int)i*62;
        CreateWindowA("STATIC",labels[i],WS_VISIBLE|WS_CHILD,14,y,650,20,window,NULL,cls.hInstance,NULL);
        d.fields[i]=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT",paths[i],WS_VISIBLE|WS_CHILD|WS_TABSTOP|ES_AUTOHSCROLL,
            14,y+22,610,24,window,(HMENU)(INT_PTR)(FIELD_ROM+i),cls.hInstance,NULL);
        SendMessageA(d.fields[i],EM_LIMITTEXT,DESKTOP_PATH_CAPACITY-1,0);
        if(i!=4) CreateWindowA("BUTTON","Browse...",WS_VISIBLE|WS_CHILD|WS_TABSTOP,632,y+22,90,24,
            window,(HMENU)(INT_PTR)(BROWSE_BASE+i),cls.hInstance,NULL);
    }
    d.speed=CreateWindowA("COMBOBOX","",WS_VISIBLE|WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST,14,392,125,220,window,NULL,cls.hInstance,NULL);
    for(i=0;i<DESKTOP_SPEED_COUNT;++i) {
        char label[32]; snprintf(label,sizeof label,"%u MHz",desktop_speeds[i]); SendMessageA(d.speed,CB_ADDSTRING,0,(LPARAM)label);
        if(desktop_speeds[i]==draft->mhz) SendMessageA(d.speed,CB_SETCURSEL,i,0);
    }
    d.serial=CreateWindowA("BUTTON","Show serial window",WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_AUTOCHECKBOX,160,392,225,26,window,NULL,cls.hInstance,NULL);
    SendMessageA(d.serial,BM_SETCHECK,draft->serial?BST_CHECKED:BST_UNCHECKED,0);
    d.vera=CreateWindowA("COMBOBOX","",WS_VISIBLE|WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST,400,392,300,100,window,NULL,cls.hInstance,NULL);
    SendMessageA(d.vera,CB_ADDSTRING,0,(LPARAM)"VERA rev4 (legacy)");
    SendMessageA(d.vera,CB_ADDSTRING,0,(LPARAM)"VERA R48.156.1");
    SendMessageA(d.vera,CB_ADDSTRING,0,(LPARAM)"VERA R48.156.1 - Z80 board reads");
    SendMessageA(d.vera,CB_SETCURSEL,draft->vera_profile,0);
    d.rtc=CreateWindowA("BUTTON","RTC connected",WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_AUTOCHECKBOX,14,430,170,26,window,NULL,cls.hInstance,NULL);
    SendMessageA(d.rtc,BM_SETCHECK,draft->rtc_present?BST_CHECKED:BST_UNCHECKED,0);
    CreateWindowA("STATIC","STAGE0/SYSTEM boot from SD. Rebuild after changes.",WS_VISIBLE|WS_CHILD,195,432,525,22,window,NULL,cls.hInstance,NULL);
    CreateWindowA("BUTTON","Build new SD image...",WS_VISIBLE|WS_CHILD|WS_TABSTOP,14,474,200,30,window,(HMENU)(INT_PTR)BUILD_IMAGE,cls.hInstance,NULL);
    CreateWindowA("BUTTON","Apply and restart",WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_DEFPUSHBUTTON,430,474,170,30,window,(HMENU)(INT_PTR)IDOK,cls.hInstance,NULL);
    CreateWindowA("BUTTON","Cancel",WS_VISIBLE|WS_CHILD|WS_TABSTOP,614,474,108,30,window,(HMENU)(INT_PTR)IDCANCEL,cls.hInstance,NULL);
    EnumChildWindows(window,settings_font,(LPARAM)GetStockObject(DEFAULT_GUI_FONT));
    EnableWindow(owner,FALSE); ShowWindow(window,SW_SHOW);
    while(!d.done) {
        int result=GetMessageA(&message,NULL,0,0);
        if(result<=0) { if(!result) PostQuitMessage((int)message.wParam); break; }
        if(!IsDialogMessageA(window,&message)) { TranslateMessage(&message); DispatchMessageA(&message); }
    }
    EnableWindow(owner,TRUE); DestroyWindow(window); SetActiveWindow(owner);
    if(d.applied) *draft=d.draft;
    return d.applied;
}

typedef struct {
    HWND keys[EMU_PAD_BUTTONS],buttons[EMU_PAD_BUTTONS];
    emu_pad_bindings draft; bool done,applied;
} bindings_dialog;
static void binding_select(HWND combo,unsigned value)
{
    LRESULT i,count=SendMessageA(combo,CB_GETCOUNT,0,0);
    for(i=0;i<count;++i) if((unsigned)SendMessageA(combo,CB_GETITEMDATA,(WPARAM)i,0)==value) {
        SendMessageA(combo,CB_SETCURSEL,(WPARAM)i,0); return;
    }
    SendMessageA(combo,CB_SETCURSEL,0,0);
}
static void binding_item(HWND combo,const char *label,unsigned value)
{
    LRESULT at=SendMessageA(combo,CB_ADDSTRING,0,(LPARAM)label);
    if(at>=0) SendMessageA(combo,CB_SETITEMDATA,(WPARAM)at,(LPARAM)value);
}
static LRESULT CALLBACK bindings_proc(HWND window,UINT message,WPARAM wp,LPARAM lp)
{
    bindings_dialog *d=(bindings_dialog *)GetWindowLongPtrA(window,GWLP_USERDATA); unsigned i;
    if(message==WM_NCCREATE) { SetWindowLongPtrA(window,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTA *)lp)->lpCreateParams); return TRUE; }
    if(message==WM_CLOSE) { d->done=true; return 0; }
    if(message==WM_COMMAND) {
        if(LOWORD(wp)==IDCANCEL) d->done=true;
        if(LOWORD(wp)==100) {
            emu_pad_bindings_default(&d->draft);
            for(i=0;i<EMU_PAD_BUTTONS;++i) { binding_select(d->keys[i],d->draft.keys[i]); binding_select(d->buttons[i],d->draft.buttons[i]); }
        }
        if(LOWORD(wp)==IDOK) {
            for(i=0;i<EMU_PAD_BUTTONS;++i) {
                LRESULT key=SendMessageA(d->keys[i],CB_GETCURSEL,0,0),button=SendMessageA(d->buttons[i],CB_GETCURSEL,0,0);
                d->draft.keys[i]=(unsigned)SendMessageA(d->keys[i],CB_GETITEMDATA,(WPARAM)key,0);
                d->draft.buttons[i]=(unsigned)SendMessageA(d->buttons[i],CB_GETITEMDATA,(WPARAM)button,0);
            }
            if(!emu_pad_bindings_valid(&d->draft)) MessageBoxA(window,"Choose a different key/button for each action, or select Unassigned.","Controller keys",MB_OK|MB_ICONERROR);
            else { d->applied=d->done=true; }
        }
        return 0;
    }
    return DefWindowProcA(window,message,wp,lp);
}
bool desktop_bindings_dialog(HWND owner,emu_pad_bindings *bindings)
{
    static const char *physical[]={"A (south)","X (west)","Back","Start","D-pad Up","D-pad Down",
        "D-pad Left","D-pad Right","B (east)","Y (north)","Left shoulder","Right shoulder"};
    bindings_dialog d; WNDCLASSA cls; HWND window; MSG message; unsigned i,key;
    memset(&d,0,sizeof d); d.draft=*bindings; memset(&cls,0,sizeof cls);
    cls.lpfnWndProc=bindings_proc; cls.hInstance=GetModuleHandleA(NULL); cls.hCursor=LoadCursor(NULL,IDC_ARROW);
    cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); cls.lpszClassName="JRE8BOSBindings"; RegisterClassA(&cls);
    window=CreateWindowExA(WS_EX_DLGMODALFRAME,cls.lpszClassName,"Controller keys and buttons",WS_CAPTION|WS_SYSMENU,
        CW_USEDEFAULT,CW_USEDEFAULT,620,540,owner,NULL,cls.hInstance,&d);
    if(!window) return false;
    CreateWindowA("STATIC","SNES action",WS_CHILD|WS_VISIBLE,16,12,110,20,window,NULL,cls.hInstance,NULL);
    CreateWindowA("STATIC","Keyboard key",WS_CHILD|WS_VISIBLE,145,12,200,20,window,NULL,cls.hInstance,NULL);
    CreateWindowA("STATIC","XInput button",WS_CHILD|WS_VISIBLE,365,12,200,20,window,NULL,cls.hInstance,NULL);
    for(i=0;i<EMU_PAD_BUTTONS;++i) {
        int y=38+(int)i*32;
        CreateWindowA("STATIC",emu_pad_names[i],WS_CHILD|WS_VISIBLE,16,y+4,110,20,window,NULL,cls.hInstance,NULL);
        d.keys[i]=CreateWindowA("COMBOBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST,145,y,200,220,window,NULL,cls.hInstance,NULL);
        d.buttons[i]=CreateWindowA("COMBOBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST,365,y,220,220,window,NULL,cls.hInstance,NULL);
        binding_item(d.keys[i],"Unassigned",0); binding_item(d.buttons[i],"Unassigned",0);
        for(key=8;key<256;++key) if(emu_pad_key_allowed(key)) {
            char label[80]; UINT scan=MapVirtualKeyA(key,MAPVK_VK_TO_VSC_EX);
            LONG key_bits=(LONG)((scan&255)<<16)|((scan&0xff00)?(1L<<24):0);
            if(scan && GetKeyNameTextA(key_bits,label,sizeof label)) binding_item(d.keys[i],label,key);
        }
        for(key=0;key<EMU_PAD_BUTTONS;++key) binding_item(d.buttons[i],physical[key],1u<<key);
        binding_select(d.keys[i],d.draft.keys[i]); binding_select(d.buttons[i],d.draft.buttons[i]);
    }
    CreateWindowA("BUTTON","Defaults",WS_CHILD|WS_VISIBLE|WS_TABSTOP,16,450,110,30,window,(HMENU)(INT_PTR)100,cls.hInstance,NULL);
    CreateWindowA("BUTTON","Apply",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,365,450,100,30,window,(HMENU)(INT_PTR)IDOK,cls.hInstance,NULL);
    CreateWindowA("BUTTON","Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,480,450,100,30,window,(HMENU)(INT_PTR)IDCANCEL,cls.hInstance,NULL);
    EnumChildWindows(window,settings_font,(LPARAM)GetStockObject(DEFAULT_GUI_FONT)); EnableWindow(owner,FALSE); ShowWindow(window,SW_SHOW);
    while(!d.done) {
        int next=GetMessageA(&message,NULL,0,0); if(next<=0) { if(!next) PostQuitMessage((int)message.wParam); break; }
        if(!IsDialogMessageA(window,&message)) { TranslateMessage(&message); DispatchMessageA(&message); }
    }
    EnableWindow(owner,TRUE); DestroyWindow(window); SetActiveWindow(owner);
    if(d.applied) *bindings=d.draft;
    return d.applied;
}
