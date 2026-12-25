#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <xinput.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include "jre8emu/video.h"
#include "jre8emu/lcd.h"
#include "jre8emu/host_input.h"
#include "jre8emu/snapshot.h"
#include "jre8emu/replay.h"
#include "jre8emu/debug.h"
#include "jre8emu/file.h"
#include "jre8emu/terminal.h"
#include "audio_win32.h"
#include "settings.h"

enum { VIDEO, SERIAL, PANEL, WINDOW_COUNT, CMD_PAUSE=100, CMD_RESET, CMD_TURBO, CMD_PAD, CMD_MUTE,
       CMD_CPU,CMD_SPEED,CMD_SERIAL,CMD_SETTINGS,CMD_INFO,CMD_SD_SAVE,CMD_SD_LOAD,CMD_SD_DISCARD,CMD_AUDIO_RETRY,
       CMD_STATE_SAVE,CMD_STATE_LOAD,CMD_STEP,CMD_RECORD_START,CMD_RECORD_STOP,CMD_BINDINGS };
enum { PANEL_LIVE_TOP=164,PANEL_LIVE_HEIGHT=504,PANEL_COMPACT_HEIGHT=154,PANEL_WIDTH=520 };
typedef DWORD (WINAPI *get_gamepad_fn)(DWORD,XINPUT_STATE *);
typedef struct { HDC dc; HBITMAP bitmap; HGDIOBJ original; int width,height; } window_buffer;
typedef struct {
    uint16_t pc,sp;
    uint64_t time_bucket,hz,sd_reads,sd_writes,input_overflow,audio_dropped;
    unsigned pending,audio_error,fault,address;
    uint8_t bank,flags,leds,sd_dirty,lcd_display,lcd_address,lcd_cgram_mode,lcd_shift,lcd_function,ddram[128],cgram[64];
} panel_sample;
typedef struct {
    CRITICAL_SECTION lock;
    HANDLE worker;
    emu_machine *machine;
    emu_runner *runner;
    emu_host_input input;
    emu_replay record;
    bool recording;
    char record_path[DESKTOP_PATH_CAPACITY];
    win_audio audio;
    desktop_settings settings;
    unsigned active,session_generation;
    HWND windows[WINDOW_COUNT],pause_button,turbo_button,pad_select;
    HWND cpu_select,speed_select,serial_toggle,mute_toggle,info_toggle;
    HFONT font;
    HMODULE xinput;
    get_gamepad_fn get_gamepad;
    bool quit,paused,turbo,dirty,smoke,sent_test;
    bool test_switch;
    unsigned test_stage;
    unsigned keyboard_port,mouse_buttons;
    bool pad_keys[256],mouse_valid;
    POINT mouse;
    uint64_t hz;
    emu_result fault;
    emu_terminal terminal;
    char raw[65536];
    unsigned raw_count;
    uint32_t frame[EMU_VIDEO_WIDTH*EMU_VIDEO_HEIGHT];
    unsigned paints[WINDOW_COUNT];
    window_buffer buffers[WINDOW_COUNT];
    panel_sample last_panel;
    ULONGLONG panel_deadline;
    bool panel_sample_valid;
    bool arranging,updating_scroll;
    int info_scroll;
    const char *report;
} desktop;
static desktop app;
static void record_event(emu_input_kind kind,int a,int b,int c)
{
    if(app.recording && !app.record.failed && emu_replay_append(&app.record,
        (emu_input_event){app.machine->now,(uint32_t)kind,a,b,c})!=EMU_OK) app.record.failed=true;
}
static emu_result desktop_key(uint8_t scan,bool extended,bool down)
{
    record_event(EMU_INPUT_KEY,scan,(extended?1:0)|(down?2:0),0);
    return emu_host_key(&app.input,scan,extended,down);
}
static emu_result desktop_mouse(int dx,int dy,uint8_t buttons)
{
    record_event(EMU_INPUT_MOUSE,dx,dy,buttons);
    return emu_host_mouse(&app.input,dx,dy,buttons);
}
static emu_result desktop_pad(unsigned port,uint16_t buttons)
{
    if(port<4 && app.input.snes[port]!=buttons) record_event(EMU_INPUT_PAD,(int)port,buttons,0);
    return emu_host_snes(&app.input,port,buttons);
}
static void desktop_release(void)
{ record_event(EMU_INPUT_RELEASE,0,0,0); emu_host_release(&app.input); }
static void sync_controls(void);
static void arrange_windows(bool fit_video);
static void update_info_scrollbar(void);
static void save_settings(void)
{
    if(!app.smoke && !desktop_settings_save(&app.settings))
        MessageBoxA(app.windows[PANEL],"Could not save emulator settings. Check access to emulator/settings.local.ini.","Settings",MB_OK|MB_ICONERROR);
}
static void audio_sample(void *context,int16_t left,int16_t right)
{
    (void)context;
    win_audio_sample(&app.audio,left,right,!app.turbo && !app.paused);
}

static void clear_terminal(void) { emu_terminal_init(&app.terminal); }
static void terminal_byte(void *context,emu_tick tick,uint8_t ch)
{
    (void)context; (void)tick;
    if(app.raw_count<sizeof app.raw-1) app.raw[app.raw_count++]=(char)ch;
    emu_terminal_write(&app.terminal,ch); app.dirty=true;
}
static void scroll_terminal(HWND window,int lines)
{
    RECT area; unsigned rows;
    GetClientRect(window,&area); rows=(unsigned)(area.bottom>16?(area.bottom-16)/18:1);
    EnterCriticalSection(&app.lock); emu_terminal_scroll(&app.terminal,lines,rows);
    app.dirty=true; LeaveCriticalSection(&app.lock); InvalidateRect(window,NULL,FALSE);
}
static void queue_serial(const uint8_t *bytes,unsigned count)
{
    emu_result result=emu_uart_queue_input(&app.machine->uart,bytes,count,app.machine->now);
    unsigned i;
    if(result==EMU_OK) {
        app.terminal.view_offset=0;
        for(i=0;i<count;++i) record_event(EMU_INPUT_SERIAL,bytes[i],0,0);
    }
    if(result!=EMU_OK) MessageBeep(MB_ICONWARNING);
}
static DWORD WINAPI emulate(void *unused)
{
    LARGE_INTEGER frequency,previous,current;
    double credit=0;
    unsigned generation=0;
    (void)unused;
    QueryPerformanceFrequency(&frequency); QueryPerformanceCounter(&previous);
    for(;;) {
        uint64_t count=0;
        QueryPerformanceCounter(&current);
        EnterCriticalSection(&app.lock);
        if(app.quit) { LeaveCriticalSection(&app.lock); break; }
        if(generation!=app.session_generation) { generation=app.session_generation; credit=0; previous=current; }
        if(app.paused || app.fault!=EMU_OK) credit=0;
        else {
            if(app.turbo) count=32768;
            else {
                double delta=(double)(current.QuadPart-previous.QuadPart)/(double)frequency.QuadPart;
                if(delta>0.1) delta=0.1;
                credit+=delta*(double)app.hz;
                count=(uint64_t)credit; if(count>32768) count=32768;
                credit-=(double)count;
                /* Slow hosts slow virtual time instead of accumulating an
                 * unlimited catch-up backlog that starves host input. */
                if(credit>(double)app.hz/10) credit=(double)app.hz/10;
            }
            if(count) {
                record_event(EMU_INPUT_DRAIN,0,0,0);
                emu_host_input_drain(&app.input,&app.machine->gpio);
                app.fault=emu_runner_cycles(app.runner,count);
            }
        }
        previous=current;
        LeaveCriticalSection(&app.lock);
        /* Yield a full timer quantum: repeatedly reacquiring a critical section
         * with Sleep(0) can starve the UI even when each CPU batch is small. */
        Sleep(1);
    }
    return 0;
}
static void reset_machine(void)
{
    desktop_release();
    if(!app.machine->gpio.adapter.enabled) memset(&app.input,0,sizeof app.input);
    memset(app.pad_keys,0,sizeof app.pad_keys); app.mouse_valid=false; app.mouse_buttons=0;
    emu_runner_destroy(app.runner);
    emu_machine_reset(app.machine);
    app.fault=emu_runner_init(app.runner,app.machine,app.hz);
    app.machine->uart.output=terminal_byte;
    win_audio_clear(&app.audio);
    clear_terminal(); memset(app.raw,0,sizeof app.raw); app.raw_count=0; app.dirty=true;
    ++app.session_generation;
}
static bool storage_action(HWND owner,unsigned command)
{
    OPENFILENAMEA dialog; char path[DESKTOP_PATH_CAPACITY]={0};
    emu_result result=EMU_OK; bool chosen=true,paused;
    EnterCriticalSection(&app.lock); paused=app.paused; app.paused=true; LeaveCriticalSection(&app.lock);
    memset(&dialog,0,sizeof dialog); dialog.lStructSize=sizeof dialog; dialog.hwndOwner=owner;
    dialog.lpstrFile=path; dialog.nMaxFile=sizeof path; dialog.lpstrDefExt="ovl";
    dialog.lpstrFilter="SD write overlays (*.ovl)\0*.ovl\0All files\0*.*\0";
    dialog.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    if(command==CMD_SD_SAVE) { dialog.Flags|=OFN_OVERWRITEPROMPT; chosen=GetSaveFileNameA(&dialog)!=0; }
    else if(command==CMD_SD_LOAD) {
        chosen=MessageBoxA(owner,"Load saved SD changes and reset this system? Unsaved changes will be discarded.",
            "Load SD changes",MB_OKCANCEL|MB_ICONQUESTION)==IDOK;
        dialog.Flags|=OFN_FILEMUSTEXIST;
        if(chosen) chosen=GetOpenFileNameA(&dialog)!=0;
    } else chosen=MessageBoxA(owner,"Discard all SD changes and reset this system to its base image?",
        "Discard SD changes",MB_OKCANCEL|MB_ICONQUESTION)==IDOK;
    EnterCriticalSection(&app.lock);
    if(chosen) {
        if(command==CMD_SD_SAVE) result=emu_sd_overlay_save(&app.machine->vera.card,path);
        else if(command==CMD_SD_LOAD) result=emu_sd_overlay_load(&app.machine->vera.card,path);
        else emu_sd_overlay_discard(&app.machine->vera.card);
        if(result==EMU_OK && command!=CMD_SD_SAVE) reset_machine();
    }
    app.paused=paused; LeaveCriticalSection(&app.lock);
    if(chosen && result!=EMU_OK) MessageBoxA(owner,"The SD changes could not be saved or loaded. The base image and existing session are preserved.",
        "SD changes",MB_OK|MB_ICONERROR);
    return chosen && result==EMU_OK;
}
static bool confirm_storage(HWND owner)
{
    bool dirty; int answer;
    EnterCriticalSection(&app.lock); dirty=app.machine && app.machine->vera.card.overlay_dirty; LeaveCriticalSection(&app.lock);
    if(!dirty) return true;
    answer=MessageBoxA(owner,"Save this system's unsaved SD changes before leaving it?", "Unsaved SD changes",MB_YESNOCANCEL|MB_ICONQUESTION);
    if(answer==IDCANCEL) return false;
    return answer==IDNO || storage_action(owner,CMD_SD_SAVE);
}
static bool stop_recording(HWND owner)
{
    emu_result result; int answer;
    if(!app.recording) return true;
    for(;;) {
        bool failed;
        EnterCriticalSection(&app.lock); failed=app.record.failed;
        result=emu_replay_save(&app.record,app.record_path);
        if(result==EMU_OK) app.recording=false;
        LeaveCriticalSection(&app.lock);
        if(result==EMU_OK) return true;
        if(failed) answer=MessageBoxA(owner,
            "Recording exceeded its event limit or ran out of memory and is incomplete. Discard it? Any existing recording is preserved.",
            "Recording",MB_YESNO|MB_ICONERROR)==IDYES?IDNO:IDCANCEL;
        else answer=MessageBoxA(owner,
            "Input recording could not be saved. Retry? Choose No to discard this recording, or Cancel to keep it for later. Any existing recording is preserved.",
            "Recording",MB_YESNOCANCEL|MB_ICONERROR);
        if(answer==IDYES) continue;
        if(answer==IDCANCEL) return false;
        EnterCriticalSection(&app.lock); app.recording=false; emu_replay_free(&app.record); LeaveCriticalSection(&app.lock);
        return true;
    }
}
static void state_action(HWND owner,unsigned command)
{
    OPENFILENAMEA dialog; char path[DESKTOP_PATH_CAPACITY]={0}; bool chosen,paused;
    emu_result result=EMU_OK;
    if(command==CMD_RECORD_STOP) { (void)stop_recording(owner); return; }
    EnterCriticalSection(&app.lock); paused=app.paused; app.paused=true; LeaveCriticalSection(&app.lock);
    memset(&dialog,0,sizeof dialog); dialog.lStructSize=sizeof dialog; dialog.hwndOwner=owner;
    dialog.lpstrFile=path; dialog.nMaxFile=sizeof path; dialog.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    dialog.lpstrDefExt=command==CMD_RECORD_START?"replay":"state";
    dialog.lpstrFilter=command==CMD_RECORD_START?"Input recordings\0*.replay\0All files\0*.*\0":"Emulator snapshots\0*.state\0All files\0*.*\0";
    if(command==CMD_STATE_LOAD) { dialog.Flags|=OFN_FILEMUSTEXIST; chosen=GetOpenFileNameA(&dialog)!=0; }
    else { dialog.Flags|=OFN_OVERWRITEPROMPT; chosen=GetSaveFileNameA(&dialog)!=0; }
    EnterCriticalSection(&app.lock);
    if(chosen) {
        if(command==CMD_STATE_SAVE) result=emu_snapshot_save(app.runner,&app.input,path);
        else if(command==CMD_STATE_LOAD) {
            result=emu_snapshot_load(app.runner,&app.input,path);
            if(result==EMU_OK) {
                app.hz=app.runner->clock.denominator; app.fault=app.runner->faulted?EMU_INVALID:EMU_OK; paused=true;
                /* A snapshot's clean overlay may only have been saved on a
                 * different host. Require an explicit local save/discard. */
                if(app.machine->vera.card.overlay) app.machine->vera.card.overlay_dirty=true;
                win_audio_clear(&app.audio); ++app.session_generation; app.panel_sample_valid=false;
            }
        } else {
            char checkpoint[DESKTOP_PATH_CAPACITY+8];
            snprintf(checkpoint,sizeof checkpoint,"%s.state",path);
            if(app.machine->vera.card.image && emu_file_same(app.machine->vera.card.image,path)) result=EMU_INVALID;
            else result=emu_snapshot_save(app.runner,&app.input,checkpoint);
            if(result==EMU_OK) result=emu_replay_begin(&app.record,app.runner,&app.input);
            if(result==EMU_OK) { snprintf(app.record_path,sizeof app.record_path,"%s",path); app.recording=true; }
        }
    }
    app.paused=paused; SetWindowTextA(app.pause_button,paused?"Resume":"Pause"); LeaveCriticalSection(&app.lock);
    if(chosen && result!=EMU_OK) MessageBoxA(owner,"The snapshot or recording could not be saved or loaded. Check file identity and access.","State",MB_OK|MB_ICONERROR);
}
/* Validate a candidate before replacing the current session. The runner stays
 * at its allocated address: scheduler callbacks hold a pointer to that runner. */
static bool start_profile(unsigned cpu,const desktop_profile *p,char *error,size_t capacity)
{
    emu_machine *machine=malloc(sizeof *machine); emu_runner *runner=malloc(sizeof *runner);
    emu_result result; const emu_board *board=emu_board_find(desktop_cpu_names[cpu]);
    if(!machine || !runner) { free(machine); free(runner); snprintf(error,capacity,"Cannot allocate an emulator session."); return false; }
    emu_machine_init(machine,board);
    result=emu_vera_set_profile(&machine->vera,(uint8_t)p->vera_profile);
    if(result!=EMU_OK) { snprintf(error,capacity,"Invalid VERA profile."); goto failed; }
    if(!p->rtc_present) emu_rtc_power(&machine->gpio.rtc,false,false);
    if(p->firmware[0]) {
        result=emu_adapter_load(&machine->gpio.adapter,p->firmware,0);
        if(result!=EMU_OK) { snprintf(error,capacity,"Cannot load ATtiny firmware '%s': %s",p->firmware,emu_result_name(result)); goto failed; }
    }
    result=emu_rom_load(machine,p->rom);
    if(result!=EMU_OK) { snprintf(error,capacity,"Cannot load 32 KiB ROM '%s': %s",p->rom,emu_result_name(result)); goto failed; }
    result=emu_sd_open(&machine->vera.card,p->image);
    if(result!=EMU_OK) { snprintf(error,capacity,"Cannot load SD image '%s': %s. Open Settings to choose an image or build one.",p->image,emu_result_name(result)); goto failed; }
    result=emu_runner_init(runner,machine,(uint64_t)p->mhz*1000000);
    if(result!=EMU_OK) { snprintf(error,capacity,"CPU initialization failed: %s",emu_result_name(result)); goto failed; }
    if(app.runner) { emu_runner_destroy(app.runner); free(app.runner); }
    if(app.machine) { emu_machine_destroy(app.machine); free(app.machine); }
    app.machine=machine; app.runner=runner; app.active=cpu;
    app.settings.cpu[cpu]=*p; app.settings.selected=cpu;
    app.hz=(uint64_t)p->mhz*1000000; app.turbo=p->turbo; app.audio.muted=p->muted;
    app.keyboard_port=p->keyboard_port; app.paused=false; app.fault=EMU_OK;
    memset(&app.input,0,sizeof app.input); memset(app.pad_keys,0,sizeof app.pad_keys);
    app.input.firmware=machine->gpio.adapter.enabled;
    app.mouse_valid=false; app.mouse_buttons=0; app.sent_test=false; app.test_stage=0;
    machine->uart.output=terminal_byte; machine->vera.audio.output=audio_sample;
    win_audio_clear(&app.audio); clear_terminal(); memset(app.raw,0,sizeof app.raw);
    app.raw_count=0; app.dirty=true; ++app.session_generation;
    app.info_scroll=0; app.panel_sample_valid=false;
    return true;
failed:
    emu_machine_destroy(machine); free(machine); free(runner); return false;
}
static void sync_controls(void)
{
    const desktop_profile *p=&app.settings.cpu[app.active]; unsigned i;
    if(!app.windows[PANEL]) return;
    SendMessageA(app.cpu_select,CB_SETCURSEL,app.active,0);
    for(i=0;i<DESKTOP_SPEED_COUNT;++i) if(desktop_speeds[i]==p->mhz) SendMessageA(app.speed_select,CB_SETCURSEL,i,0);
    SendMessageA(app.serial_toggle,BM_SETCHECK,p->serial?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageA(app.mute_toggle,BM_SETCHECK,p->muted?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageA(app.pad_select,CB_SETCURSEL,p->keyboard_port,0);
    SetWindowTextA(app.pause_button,app.paused?"Resume":"Pause");
    SetWindowTextA(app.turbo_button,app.turbo?"Turbo (muted)":"Real time");
    SetWindowTextA(app.info_toggle,p->show_info?"- Hide information":"+ Show information");
    if(!p->serial) ShowWindow(app.windows[SERIAL],SW_HIDE);
    arrange_windows(true);
    if(p->serial) ShowWindow(app.windows[SERIAL],SW_SHOWNOACTIVATE);
    InvalidateRect(app.windows[PANEL],NULL,FALSE); InvalidateRect(app.windows[VIDEO],NULL,FALSE);
}
static BOOL CALLBACK control_font(HWND child,LPARAM font)
{ SendMessageA(child,WM_SETFONT,(WPARAM)font,FALSE); return TRUE; }
static void update_info_scrollbar(void)
{
    RECT client; SCROLLINFO scroll;
    if(!app.windows[PANEL] || app.updating_scroll) return;
    app.updating_scroll=true; GetClientRect(app.windows[PANEL],&client);
    memset(&scroll,0,sizeof scroll); scroll.cbSize=sizeof scroll; scroll.fMask=SIF_RANGE|SIF_PAGE|SIF_POS;
    if(app.settings.cpu[app.active].show_info) {
        int page=client.bottom-PANEL_LIVE_TOP;
        scroll.nMax=PANEL_LIVE_HEIGHT-1; scroll.nPage=(UINT)(page>0?page:1);
        scroll.nPos=app.info_scroll;
    } else { scroll.nPage=1; app.info_scroll=0; }
    SetScrollInfo(app.windows[PANEL],SB_VERT,&scroll,TRUE);
    scroll.fMask=SIF_POS; GetScrollInfo(app.windows[PANEL],SB_VERT,&scroll); app.info_scroll=scroll.nPos;
    app.updating_scroll=false;
}
static void arrange_windows(bool fit_video)
{
    MONITORINFO monitor; RECT video,frame={0,0,0,0},work;
    const desktop_profile *p=&app.settings.cpu[app.active];
    int border_w,border_h,panel_border_h,x,y,video_w,video_h,panel_h,bottom,width,available_h;
    const int gap=12,margin=12,serial_h=300;
    if(!app.windows[VIDEO] || !app.windows[PANEL] || !app.windows[SERIAL] || app.arranging) return;
    app.arranging=true;
    memset(&monitor,0,sizeof monitor); monitor.cbSize=sizeof monitor;
    GetMonitorInfoA(MonitorFromWindow(app.windows[VIDEO],MONITOR_DEFAULTTONEAREST),&monitor); work=monitor.rcWork;
    AdjustWindowRectEx(&frame,WS_OVERLAPPEDWINDOW,FALSE,0);
    border_w=frame.right-frame.left; border_h=frame.bottom-frame.top;
    memset(&frame,0,sizeof frame);
    AdjustWindowRectEx(&frame,WS_OVERLAPPEDWINDOW,GetMenu(app.windows[PANEL])!=NULL,0);
    panel_border_h=frame.bottom-frame.top;
    GetWindowRect(app.windows[VIDEO],&video);
    available_h=work.bottom-work.top-2*margin-(p->serial?serial_h+gap:0);
    if(fit_video) {
        int client_w=EMU_VIDEO_WIDTH*2,client_h;
        int max_w=work.right-work.left-2*margin-gap-PANEL_WIDTH-border_w;
        int max_h=available_h-border_h;
        if(max_w<240) max_w=240;
        if(max_h<180) max_h=180;
        if(client_w>max_w) client_w=max_w;
        if(client_w>max_h*4/3) client_w=max_h*4/3;
        client_h=client_w*3/4;
        video_w=client_w+border_w; video_h=client_h+border_h;
        x=work.left+margin; y=work.top+margin;
    } else { video_w=video.right-video.left; video_h=video.bottom-video.top; x=video.left; y=video.top; }
    panel_h=(p->show_info?PANEL_LIVE_TOP+PANEL_LIVE_HEIGHT:PANEL_COMPACT_HEIGHT)+panel_border_h;
    if(panel_h>available_h) panel_h=available_h;
    if(panel_h<PANEL_COMPACT_HEIGHT+panel_border_h) panel_h=PANEL_COMPACT_HEIGHT+panel_border_h;
    SetWindowPos(app.windows[VIDEO],NULL,x,y,video_w,video_h,SWP_NOZORDER|SWP_NOACTIVATE);
    SetWindowPos(app.windows[PANEL],NULL,x+video_w+gap,y,PANEL_WIDTH,panel_h,SWP_NOZORDER|SWP_NOACTIVATE);
    bottom=y+(video_h>panel_h?video_h:panel_h)+gap; width=video_w+gap+PANEL_WIDTH;
    SetWindowPos(app.windows[SERIAL],NULL,x,bottom,width,serial_h,SWP_NOZORDER|SWP_NOACTIVATE);
    update_info_scrollbar(); app.arranging=false;
}
static void scroll_information(int amount,bool absolute)
{
    RECT dirty;
    app.info_scroll=absolute?amount:app.info_scroll+amount;
    update_info_scrollbar(); GetClientRect(app.windows[PANEL],&dirty); dirty.top=PANEL_LIVE_TOP;
    InvalidateRect(app.windows[PANEL],&dirty,FALSE);
}
static void text(HDC dc,int x,int y,const char *value)
{ TextOutA(dc,x,y,value,(int)strlen(value)); }
/* Called with the machine lock held. Live counters update at most five times
 * per second; paused/unchanged panels need no timer-driven paint at all. */
static void refresh_panel(void)
{
    panel_sample sample; ULONGLONG now=GetTickCount64(); RECT dirty;
    emu_cpu_state cpu;
    if(!app.settings.cpu[app.active].show_info || now<app.panel_deadline || !IsWindowVisible(app.windows[PANEL]) ||
       IsIconic(app.windows[PANEL]) || !IsWindowEnabled(app.windows[PANEL])) return;
    app.panel_deadline=now+200;
    memset(&sample,0,sizeof sample); cpu=emu_cpu_inspect(app.runner->cpu); sample.pc=cpu.pc; sample.sp=cpu.sp;
    sample.time_bucket=app.machine->now/UINT64_C(200000000); sample.hz=app.hz;
    sample.sd_reads=app.machine->vera.card.reads; sample.sd_writes=app.machine->vera.card.writes;
    sample.sd_dirty=(uint8_t)app.machine->vera.card.overlay_dirty;
    sample.input_overflow=app.input.overflow; sample.pending=app.input.count;
    sample.audio_dropped=app.audio.dropped; sample.audio_error=app.audio.error;
    sample.fault=app.fault; sample.address=app.runner->last.bus.address;
    sample.bank=app.machine->mmu.bank; sample.leds=app.machine->uart.mcr&12;
    sample.flags=(uint8_t)((app.machine->mmu.rom_disabled?1:0)|(app.machine->mmu.bank_enabled?2:0)|
        (app.paused?4:0)|(app.turbo?8:0)|(app.audio.muted?16:0));
    sample.lcd_display=app.machine->gpio.lcd_display;
    sample.lcd_address=app.machine->gpio.lcd_address;
    sample.lcd_cgram_mode=(uint8_t)app.machine->gpio.lcd_cgram_mode;
    sample.lcd_shift=app.machine->gpio.lcd_shift;
    sample.lcd_function=app.machine->gpio.lcd_function;
    memcpy(sample.ddram,app.machine->gpio.lcd_ddram,sizeof sample.ddram);
    memcpy(sample.cgram,app.machine->gpio.lcd_cgram,sizeof sample.cgram);
    if(app.panel_sample_valid && !memcmp(&sample,&app.last_panel,sizeof sample)) return;
    app.last_panel=sample; app.panel_sample_valid=true;
    GetClientRect(app.windows[PANEL],&dirty); dirty.top=PANEL_LIVE_TOP;
    InvalidateRect(app.windows[PANEL],&dirty,FALSE);
}
static void paint_panel(HDC dc)
{
    char line[256]; unsigned i,j; emu_cpu_state state=emu_cpu_inspect(app.runner->cpu);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,GetSysColor(COLOR_BTNTEXT));
    snprintf(line,sizeof line,"%s  PC %04X  SP %04X  %s",app.machine->board->cpu,
        state.pc,state.sp,app.fault!=EMU_OK?emu_result_name(app.fault):app.paused?"Paused":"Running");
    text(dc,16,62,line);
    snprintf(line,sizeof line,"Virtual time %.3fs | %.2f MHz configured",(double)app.machine->now/1e9,(double)app.hz/1e6);
    text(dc,16,86,line);
    snprintf(line,sizeof line,"ROM %s | Bank %02X %s",app.machine->mmu.rom_disabled?"reclaimed":"mapped",
        app.machine->mmu.bank,app.machine->mmu.bank_enabled?"enabled":"disabled");
    text(dc,16,110,line);
    for(i=0;i<2;++i) {
        HBRUSH brush=CreateSolidBrush((app.machine->uart.mcr&(4u<<i))?RGB(64,240,120):RGB(28,65,43));
        HGDIOBJ old=SelectObject(dc,brush); Ellipse(dc,16+(int)i*130,145,38+(int)i*130,167);
        SelectObject(dc,old); DeleteObject(brush); text(dc,48+(int)i*130,147,i?"LED 2":"LED 1");
    }
    text(dc,16,185,"HD44780 LCD - 20 x 4");
    {
        RECT bezel={16,210,460,342},glass={23,217,453,335};
        HBRUSH edge=CreateSolidBrush(RGB(48,55,45)),backlight=CreateSolidBrush(RGB(170,190,74));
        HBRUSH on=CreateSolidBrush(RGB(36,53,26)),off=CreateSolidBrush(RGB(158,178,69));
        FillRect(dc,&bezel,edge); DrawEdge(dc,&bezel,EDGE_SUNKEN,BF_RECT);
        FillRect(dc,&glass,backlight);
        for(i=0;i<4;++i) for(j=0;j<20;++j) {
            uint8_t dots[11]; unsigned x,y,rows;
            rows=emu_lcd_cell_rows(&app.machine->gpio,j,i,dots);
            if(rows==11 && i) continue;
            for(y=0;y<rows;++y) for(x=0;x<5;++x) {
                LONG left=29+(LONG)j*21+(LONG)x*3,top=222+(LONG)i*28+(LONG)y*3;
                RECT pixel={left,top,left+2,top+2};
                FillRect(dc,&pixel,(dots[y]&(16u>>x))?on:off);
            }
        }
        DeleteObject(edge); DeleteObject(backlight); DeleteObject(on); DeleteObject(off);
    }
    snprintf(line,sizeof line,"SD reads %" PRIu64 " | writes %" PRIu64 " (%s)",
        app.machine->vera.card.reads,app.machine->vera.card.writes,
        app.machine->vera.card.overlay_dirty?"unsaved":"saved/base"); text(dc,16,358,line);
    snprintf(line,sizeof line,"Input pending %u | overflow %" PRIu64,app.input.count,app.input.overflow); text(dc,16,382,line);
    text(dc,16,410,"VERA focus: keyboard/mouse + 4 XInput pads");
    text(dc,16,434,"Configure keys/buttons: Input menu");
    text(dc,16,458,"Select a keyboard SNES port to enable keys");
    text(dc,16,486,"Serial focus: type or Ctrl+V to paste");
    snprintf(line,sizeof line,"Audio: %s | dropped %" PRIu64,
        app.audio.error!=MMSYSERR_NOERROR?"unavailable":app.audio.muted?"muted":app.turbo?"muted in turbo":"speakers",
        app.audio.dropped); text(dc,16,510,line);
    if(app.fault!=EMU_OK) {
        snprintf(line,sizeof line,"Stopped at %04" PRIX32 ": %s",app.runner->last.bus.address,emu_result_name(app.fault));
        SetTextColor(dc,RGB(160,45,20)); text(dc,16,538,line);
    }
}
static COLORREF terminal_color(unsigned color)
{
    unsigned on=color&8?255:170,off=color&8?85:0;
    if(!color) return RGB(9,15,22);
    return RGB(color&1?on:off,color&2?on:off,color&4?on:off);
}
static void draw_window(HWND window,unsigned kind,HDC dc)
{
    RECT area;
    GetClientRect(window,&area);
    if(kind==PANEL) FillRect(dc,&area,GetSysColorBrush(COLOR_BTNFACE));
    else { HBRUSH b=CreateSolidBrush(kind==SERIAL?RGB(9,15,22):RGB(22,29,39)); FillRect(dc,&area,b); DeleteObject(b); }
    SelectObject(dc,app.font);
    EnterCriticalSection(&app.lock);
    if(kind==VIDEO) {
        BITMAPINFO info; int width=area.right,height=area.bottom,draw_w,draw_h,left,top;
        emu_vera_render(&app.machine->vera,app.frame);
        memset(&info,0,sizeof info); info.bmiHeader.biSize=sizeof info.bmiHeader;
        info.bmiHeader.biWidth=EMU_VIDEO_WIDTH; info.bmiHeader.biHeight=-EMU_VIDEO_HEIGHT;
        info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32; info.bmiHeader.biCompression=BI_RGB;
        draw_w=width; draw_h=width*3/4;
        if(draw_h>height) { draw_h=height; draw_w=height*4/3; }
        left=(width-draw_w)/2; top=(height-draw_h)/2; SetStretchBltMode(dc,COLORONCOLOR);
        StretchDIBits(dc,left,top,draw_w,draw_h,0,0,640,480,app.frame,&info,DIB_RGB_COLORS,SRCCOPY);
    } else if(kind==SERIAL) {
        unsigned row,rows=(unsigned)(area.bottom>16?(area.bottom-16)/18:1);
        if(!rows) rows=1;
        if(rows>30) rows=30;
        SetBkMode(dc,OPAQUE);
        for(row=0;row<rows;++row) {
            const emu_terminal_cell *line=emu_terminal_line(&app.terminal,rows,row); unsigned col=0;
            if(!line) continue;
            while(col<EMU_TERM_COLS) {
                unsigned end=col+1,i,fg=line[col].fg,bg=line[col].bg; char text_line[EMU_TERM_COLS];
                while(end<EMU_TERM_COLS && line[end].fg==line[col].fg && line[end].bg==line[col].bg &&
                    line[end].attributes==line[col].attributes) ++end;
                if((line[col].attributes&EMU_TERM_BOLD) && fg<8) fg+=8;
                if(line[col].attributes&EMU_TERM_REVERSE) { unsigned swap=fg; fg=bg; bg=swap; }
                for(i=col;i<end;++i) text_line[i-col]=(char)line[i].ch;
                SetBkColor(dc,terminal_color(bg)); SetTextColor(dc,terminal_color(fg));
                TextOutA(dc,10+(int)col*9,8+(int)row*18,text_line,(int)(end-col));
                if(line[col].attributes&EMU_TERM_UNDERLINE) {
                    RECT underline={10+(LONG)col*9,24+(LONG)row*18,10+(LONG)end*9,25+(LONG)row*18};
                    HBRUSH brush=CreateSolidBrush(terminal_color(fg)); FillRect(dc,&underline,brush); DeleteObject(brush);
                }
                col=end;
            }
        }
        if(GetFocus()==window && app.terminal.cursor_visible && !app.terminal.view_offset) {
            unsigned cursor_row=app.terminal.row>=rows?rows-1:app.terminal.row;
            RECT cursor={10+(LONG)app.terminal.col*9,24+(LONG)cursor_row*18,19+(LONG)app.terminal.col*9,26+(LONG)cursor_row*18};
            FillRect(dc,&cursor,(HBRUSH)GetStockObject(WHITE_BRUSH));
        }
    } else if(app.settings.cpu[app.active].show_info) {
        int saved=SaveDC(dc);
        IntersectClipRect(dc,0,PANEL_LIVE_TOP,area.right,area.bottom);
        SetViewportOrgEx(dc,0,PANEL_LIVE_TOP-62-app.info_scroll,NULL); paint_panel(dc); RestoreDC(dc,saved);
    }
    ++app.paints[kind];
    LeaveCriticalSection(&app.lock);
}
static void release_buffer(window_buffer *buffer)
{
    if(buffer->dc) {
        SelectObject(buffer->dc,buffer->original);
        DeleteObject(buffer->bitmap); DeleteDC(buffer->dc);
    }
    memset(buffer,0,sizeof *buffer);
}
static void paint_buffered(HWND window,unsigned kind)
{
    PAINTSTRUCT ps; RECT area; HDC dc=BeginPaint(window,&ps);
    window_buffer *buffer=&app.buffers[kind];
    GetClientRect(window,&area);
    if(area.right>0 && area.bottom>0) {
        if(!buffer->dc || buffer->width!=area.right || buffer->height!=area.bottom) {
            release_buffer(buffer); buffer->dc=CreateCompatibleDC(dc);
            buffer->bitmap=CreateCompatibleBitmap(dc,area.right,area.bottom);
            if(buffer->dc && buffer->bitmap) {
                buffer->original=SelectObject(buffer->dc,buffer->bitmap);
                buffer->width=area.right; buffer->height=area.bottom;
            } else {
                if(buffer->bitmap) DeleteObject(buffer->bitmap);
                if(buffer->dc) DeleteDC(buffer->dc);
                memset(buffer,0,sizeof *buffer);
            }
        }
        if(buffer->dc) {
            draw_window(window,kind,buffer->dc);
            BitBlt(dc,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,
                ps.rcPaint.bottom-ps.rcPaint.top,buffer->dc,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY);
        } else draw_window(window,kind,dc);
    }
    EndPaint(window,&ps);
}
static bool save_preview(HWND window,unsigned kind,const char *suffix)
{
    char path[2048]; RECT area; BITMAPINFO info; BITMAPFILEHEADER header;
    HDC dc=CreateCompatibleDC(NULL); HBITMAP bitmap; HGDIOBJ old; void *pixels=NULL; FILE *file;
    bool success=false; size_t bytes;
    if(!dc) return false;
    GetClientRect(window,&area); memset(&info,0,sizeof info); memset(&header,0,sizeof header);
    info.bmiHeader.biSize=sizeof info.bmiHeader; info.bmiHeader.biWidth=area.right;
    info.bmiHeader.biHeight=-area.bottom; info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
    bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    if(!bitmap) { DeleteDC(dc); return false; }
    old=SelectObject(dc,bitmap); draw_window(window,kind,dc);
    { HWND child=GetWindow(window,GW_CHILD);
      while(child) {
          RECT bounds; int saved=SaveDC(dc);
          GetWindowRect(child,&bounds); MapWindowPoints(NULL,window,(POINT *)&bounds,2);
          SetViewportOrgEx(dc,bounds.left,bounds.top,NULL);
          SendMessageA(child,WM_PRINT,(WPARAM)dc,PRF_CLIENT|PRF_NONCLIENT|PRF_ERASEBKGND|PRF_CHILDREN);
          RestoreDC(dc,saved); child=GetWindow(child,GW_HWNDNEXT);
      } }
    GdiFlush();
    bytes=(size_t)area.right*(size_t)area.bottom*4;
    header.bfType=0x4d42; header.bfOffBits=sizeof header+sizeof info.bmiHeader;
    header.bfSize=header.bfOffBits+(DWORD)bytes;
    snprintf(path,sizeof path,"%s.%s.bmp",app.report,suffix);
    file=fopen(path,"wbx");
    if(file) {
        success=fwrite(&header,1,sizeof header,file)==sizeof header &&
            fwrite(&info.bmiHeader,1,sizeof info.bmiHeader,file)==sizeof info.bmiHeader &&
            fwrite(pixels,1,bytes,file)==bytes;
        if(fclose(file)!=0) success=false;
    }
    SelectObject(dc,old); DeleteObject(bitmap); DeleteDC(dc); return success;
}
static void paste_serial(HWND window)
{
    if(OpenClipboard(window)) {
        HANDLE data=GetClipboardData(CF_UNICODETEXT);
        if(data) {
            const WCHAR *value=GlobalLock(data);
            if(value) {
                uint8_t bytes[EMU_UART_INPUT_CAPACITY]; unsigned count=0,i; bool too_long=false;
                for(i=0;value[i];++i) {
                    WCHAR c=value[i];
                    if(c=='\n' && i && value[i-1]=='\r') continue;
                    if(c=='\n') c='\r';
                    if(c>127) continue;
                    if(count==sizeof bytes) { too_long=true; break; }
                    bytes[count++]=(uint8_t)c;
                }
                if(too_long) MessageBeep(MB_ICONWARNING); else queue_serial(bytes,count);
                GlobalUnlock(data);
            }
        }
        CloseClipboard();
    }
}
/* Host virtual key to PS/2 set 2. Translate the physical key, not WM_CHAR:
 * firmware applies US shift/caps/control and generates adapter packets. */
static uint8_t key_scan(WPARAM vk,LPARAM flags,bool *extended)
{
    static const uint8_t letters[]={0x1c,0x32,0x21,0x23,0x24,0x2b,0x34,0x33,0x43,0x3b,0x42,0x4b,0x3a,0x31,0x44,0x4d,0x15,0x2d,0x1b,0x2c,0x3c,0x2a,0x1d,0x22,0x35,0x1a};
    static const uint8_t digits[]={0x45,0x16,0x1e,0x26,0x25,0x2e,0x36,0x3d,0x3e,0x46};
    *extended=(flags&(1L<<24))!=0;
    if(vk>='A' && vk<='Z') return letters[vk-'A'];
    if(vk>='0' && vk<='9') return digits[vk-'0'];
    switch(vk) {
    case VK_SHIFT: return ((flags>>16)&255)==0x36?0x59:0x12;
    case VK_CONTROL:return 0x14; case VK_MENU:return 0x11; case VK_CAPITAL:return 0x58;
    case VK_LEFT:return 0x6b; case VK_RIGHT:return 0x74; case VK_UP:return 0x75; case VK_DOWN:return 0x72;
    case VK_RETURN:return 0x5a; case VK_ESCAPE:return 0x76; case VK_SPACE:return 0x29;
    case VK_BACK:return 0x66; case VK_TAB:return 0x0d; case VK_DELETE:return 0x71;
    case VK_HOME:return 0x6c; case VK_END:return 0x69; case VK_PRIOR:return 0x7d; case VK_NEXT:return 0x7a;
    case VK_INSERT:return 0x70; case VK_OEM_MINUS:return 0x4e; case VK_OEM_PLUS:return 0x55;
    case VK_OEM_4:return 0x54; case VK_OEM_6:return 0x5b; case VK_OEM_5:return 0x5d;
    case VK_OEM_1:return 0x4c; case VK_OEM_7:return 0x52; case VK_OEM_COMMA:return 0x41;
    case VK_OEM_PERIOD:return 0x49; case VK_OEM_2:return 0x4a; case VK_OEM_3:return 0x0e;
    case VK_F1:return 0x05; case VK_F2:return 0x06; case VK_F3:return 0x04; case VK_F4:return 0x0c;
    case VK_F5:return 0x03; case VK_F6:return 0x0b; case VK_F7:return 0x83; case VK_F8:return 0x0a;
    case VK_F9:return 0x01; case VK_F10:return 0x09; case VK_F11:return 0x78; case VK_F12:return 0x07;
    default:return 0;
    }
}
static uint16_t keyboard_pad(void)
{ return emu_pad_keyboard(&app.settings.cpu[app.active].bindings,app.pad_keys); }
static bool pad_key(WPARAM vk,LPARAM flags,bool down)
{
    unsigned key=(unsigned)vk;
    if(vk==VK_SHIFT) key=((flags>>16)&255)==0x36?VK_RSHIFT:VK_LSHIFT;
    if(vk==VK_CONTROL) key=(flags&(1L<<24))?VK_RCONTROL:VK_LCONTROL;
    if(vk==VK_MENU) key=(flags&(1L<<24))?VK_RMENU:VK_LMENU;
    return app.keyboard_port && emu_pad_key_event(&app.settings.cpu[app.active].bindings,app.pad_keys,key,down);
}
static void poll_gamepads(void)
{
    unsigned i;
    bool focused=GetFocus()==app.windows[VIDEO];
    for(i=0;i<4;++i) {
        uint16_t mask=0; XINPUT_STATE state;
        if(focused && app.get_gamepad && app.get_gamepad(i,&state)==ERROR_SUCCESS) {
            WORD b=state.Gamepad.wButtons;
            if(b&XINPUT_GAMEPAD_A) mask|=1; if(b&XINPUT_GAMEPAD_X) mask|=2;
            if(b&XINPUT_GAMEPAD_BACK) mask|=4; if(b&XINPUT_GAMEPAD_START) mask|=8;
            if((b&XINPUT_GAMEPAD_DPAD_UP)||state.Gamepad.sThumbLY>16000) mask|=16;
            if((b&XINPUT_GAMEPAD_DPAD_DOWN)||state.Gamepad.sThumbLY< -16000) mask|=32;
            if((b&XINPUT_GAMEPAD_DPAD_LEFT)||state.Gamepad.sThumbLX< -16000) mask|=64;
            if((b&XINPUT_GAMEPAD_DPAD_RIGHT)||state.Gamepad.sThumbLX>16000) mask|=128;
            if(b&XINPUT_GAMEPAD_B) mask|=256; if(b&XINPUT_GAMEPAD_Y) mask|=512;
            if(b&XINPUT_GAMEPAD_LEFT_SHOULDER) mask|=1024; if(b&XINPUT_GAMEPAD_RIGHT_SHOULDER) mask|=2048;
        }
        mask=emu_pad_physical(&app.settings.cpu[app.active].bindings,mask);
        if(focused && app.keyboard_port==i+1) mask|=keyboard_pad();
        (void)desktop_pad(i,mask);
    }
}
static void finish_smoke(void)
{
    FILE *file; bool success; unsigned i;
    uint32_t first=app.frame[0]; bool visible=false;
    for(i=1;i<640*480;++i) if(app.frame[i]!=first) { visible=true; break; }
    success=app.fault==EMU_OK && app.sent_test && app.test_stage==2 && strstr(app.raw," entries") &&
        strstr(strstr(app.raw," entries")+8," entries") &&
        strstr(app.raw,"SYSTEM.BIN") && visible && app.paints[0] && app.paints[1] && app.paints[2];
    success=save_preview(app.windows[VIDEO],VIDEO,"vera") && success;
    success=save_preview(app.windows[SERIAL],SERIAL,"serial") && success;
    success=save_preview(app.windows[PANEL],PANEL,"panel") && success;
    {
        /* Explicit visual fixture, separate from the real guest screenshots. */
        emu_gpio backup=app.machine->gpio;
        static const unsigned rows[]={0,0x40,0x14,0x54};
        static const char *labels[]={"HD44780 20x4 display","Hello, JRE8BOS!","0123456789 abcdefghij","Custom glyph: "};
        memset(app.machine->gpio.lcd_ddram,' ',128);
        for(i=0;i<4;++i) memcpy(app.machine->gpio.lcd_ddram+rows[i],labels[i],strlen(labels[i]));
        { static const uint8_t heart[8]={0,10,31,31,14,4,0,0};
          memcpy(app.machine->gpio.lcd_cgram,heart,8); app.machine->gpio.lcd_ddram[0x54+14]=0; }
        app.machine->gpio.lcd_display=6; app.machine->gpio.lcd_address=0x54+16;
        app.machine->gpio.lcd_cgram_mode=false;
        success=save_preview(app.windows[PANEL],PANEL,"lcd-fixture") && success;
        app.machine->gpio=backup;
    }
    file=fopen(app.report,"wx");
    if(file) {
        fprintf(file,"%s: three windows painted; SD boot, UART DIR and adapter keyboard DIR; nonuniform VERA frame\n",success?"PASS":"FAIL");
        fprintf(file,"Test stage %u; pending host %u / adapter %u; PPI %02X B %02X; shift %08" PRIX32 " bit %u; fault %s\n",
            app.test_stage,app.input.count,app.machine->gpio.input_count,app.machine->gpio.ppi[0].control,
            app.machine->gpio.ppi[0].latch[1],app.machine->gpio.shift,app.machine->gpio.bit,emu_result_name(app.fault));
        fwrite(app.raw,1,app.raw_count,file); fclose(file);
    } else success=false;
    app.quit=true; PostQuitMessage(success?0:1);
}
static LRESULT CALLBACK window_proc(HWND window,UINT message,WPARAM wparam,LPARAM lparam)
{
    unsigned kind=(unsigned)GetWindowLongPtrA(window,GWLP_USERDATA);
    if(message==WM_NCCREATE) {
        CREATESTRUCTA *create=(CREATESTRUCTA *)lparam;
        SetWindowLongPtrA(window,GWLP_USERDATA,(LONG_PTR)create->lpCreateParams);
        return TRUE;
    }
    switch(message) {
    case WM_ERASEBKGND:return 1;
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:
        if(kind==PANEL) {
            SetBkColor((HDC)wparam,GetSysColor(COLOR_BTNFACE));
            SetTextColor((HDC)wparam,GetSysColor(COLOR_BTNTEXT));
            SetBkMode((HDC)wparam,TRANSPARENT);
            return (LRESULT)(INT_PTR)GetSysColorBrush(COLOR_BTNFACE);
        }
        break;
    case WM_PAINT:paint_buffered(window,kind);return 0;
    case WM_SIZE:
        if(kind==PANEL && app.info_toggle) update_info_scrollbar();
        InvalidateRect(window,NULL,FALSE);return 0;
    case WM_EXITSIZEMOVE:
        if(kind==VIDEO) arrange_windows(false);
        return 0;
    case WM_VSCROLL:
        if(kind==PANEL && app.settings.cpu[app.active].show_info) {
            SCROLLINFO scroll; memset(&scroll,0,sizeof scroll); scroll.cbSize=sizeof scroll; scroll.fMask=SIF_ALL;
            GetScrollInfo(window,SB_VERT,&scroll);
            switch(LOWORD(wparam)) {
            case SB_LINEUP:scroll_information(-20,false);break;
            case SB_LINEDOWN:scroll_information(20,false);break;
            case SB_PAGEUP:scroll_information(-(int)scroll.nPage,false);break;
            case SB_PAGEDOWN:scroll_information((int)scroll.nPage,false);break;
            case SB_THUMBTRACK:case SB_THUMBPOSITION:scroll_information(scroll.nTrackPos,true);break;
            case SB_TOP:scroll_information(0,true);break;
            case SB_BOTTOM:scroll_information(PANEL_LIVE_HEIGHT,true);break;
            }
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        if(kind==SERIAL) { scroll_terminal(window,GET_WHEEL_DELTA_WPARAM(wparam)/WHEEL_DELTA*3); return 0; }
        if(kind==VIDEO && GetFocus()==window) {
            int delta=GET_WHEEL_DELTA_WPARAM(wparam)/WHEEL_DELTA;
            EnterCriticalSection(&app.lock); record_event(EMU_INPUT_WHEEL,delta,0,0);
            (void)emu_host_wheel(&app.input,delta); LeaveCriticalSection(&app.lock); return 0;
        }
        if(kind==PANEL && app.settings.cpu[app.active].show_info) {
            scroll_information(-GET_WHEEL_DELTA_WPARAM(wparam)/WHEEL_DELTA*60,false); return 0;
        }
        break;
    case WM_TIMER:
        EnterCriticalSection(&app.lock);
        poll_gamepads();
        win_audio_pump(&app.audio);
        if(app.smoke && !app.sent_test && app.runner->cycles>=
            (app.machine->board->id==EMU_6502?UINT64_C(40000000):UINT64_C(80000000))) {
            const char *command="DIR\r"; unsigned c;
            for(c=0;command[c];++c) SendMessageA(app.windows[SERIAL],WM_CHAR,(WPARAM)command[c],0);
            app.sent_test=true; app.test_stage=1;
        }
        if(app.smoke && app.test_stage==1 && strstr(app.raw," entries")) {
            const char *keys="DIR\r"; unsigned c;
            emu_tick now=app.machine->now; uint64_t cycles=app.runner->cycles;
            emu_cpu_state state=emu_cpu_inspect(app.runner->cpu);
            SendMessageA(app.speed_select,CB_SETCURSEL,5,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
            if(app.hz!=12000000 || app.machine->now!=now || app.runner->cycles!=cycles || emu_cpu_inspect(app.runner->cpu).pc!=state.pc)
                app.fault=EMU_INVALID;
            SendMessageA(app.speed_select,CB_SETCURSEL,4,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
            for(c=0;keys[c];++c) {
                WPARAM key=keys[c]=='\r'?VK_RETURN:(WPARAM)keys[c];
                SendMessageA(app.windows[VIDEO],WM_KEYDOWN,key,0);
                SendMessageA(app.windows[VIDEO],WM_KEYUP,key,0);
            }
            app.test_stage=2;
        }
        if(app.smoke && (app.fault!=EMU_OK || app.runner->cycles>=
            (app.machine->board->id==EMU_6502?UINT64_C(80000000):UINT64_C(160000000)))) finish_smoke();
        if(app.dirty) {
            if(IsWindowVisible(app.windows[SERIAL]) && !IsIconic(app.windows[SERIAL])) InvalidateRect(app.windows[SERIAL],NULL,FALSE);
            app.dirty=false;
        }
        refresh_panel();
        if(!app.paused && app.fault==EMU_OK && IsWindowVisible(app.windows[VIDEO]) && !IsIconic(app.windows[VIDEO]))
            InvalidateRect(app.windows[VIDEO],NULL,FALSE);
        LeaveCriticalSection(&app.lock);
        return 0;
    case WM_COMMAND:
        if(LOWORD(wparam)==CMD_BINDINGS) {
            emu_pad_bindings draft; bool paused,applied;
            EnterCriticalSection(&app.lock); draft=app.settings.cpu[app.active].bindings; paused=app.paused; app.paused=true;
            LeaveCriticalSection(&app.lock); applied=desktop_bindings_dialog(window,&draft);
            EnterCriticalSection(&app.lock);
            if(applied) { desktop_release(); memset(app.pad_keys,0,sizeof app.pad_keys);
                app.settings.cpu[app.active].bindings=draft; save_settings(); }
            app.paused=paused; LeaveCriticalSection(&app.lock); return 0;
        }
        if(app.recording && (LOWORD(wparam)==CMD_CPU || LOWORD(wparam)==CMD_SETTINGS || LOWORD(wparam)==CMD_SPEED ||
            LOWORD(wparam)==CMD_RESET || LOWORD(wparam)==CMD_STATE_LOAD || LOWORD(wparam)==CMD_RECORD_START ||
            LOWORD(wparam)==CMD_SD_SAVE || LOWORD(wparam)==CMD_SD_LOAD || LOWORD(wparam)==CMD_SD_DISCARD)) {
            MessageBoxA(window,"Stop input recording before changing or loading this system.","Input recording",MB_OK); return 0;
        }
        if(LOWORD(wparam)>=CMD_STATE_SAVE && LOWORD(wparam)<=CMD_RECORD_STOP) {
            if(LOWORD(wparam)==CMD_STEP) {
                emu_debug debug; EnterCriticalSection(&app.lock); app.paused=true;
                emu_debug_init(&debug,app.runner); app.fault=emu_debug_run(&debug,1000000,true);
                SetWindowTextA(app.pause_button,"Resume"); LeaveCriticalSection(&app.lock);
            } else if(LOWORD(wparam)!=CMD_STATE_LOAD || confirm_storage(window)) state_action(window,LOWORD(wparam));
            return 0;
        }
        if(LOWORD(wparam)>=CMD_SD_SAVE && LOWORD(wparam)<=CMD_SD_DISCARD) {
            (void)storage_action(window,LOWORD(wparam)); return 0;
        }
        if(LOWORD(wparam)==CMD_CPU && HIWORD(wparam)==CBN_SELCHANGE) {
            unsigned cpu=(unsigned)SendMessageA(app.cpu_select,CB_GETCURSEL,0,0);
            if(cpu<DESKTOP_CPU_COUNT && cpu!=app.active) {
                desktop_profile draft=app.settings.cpu[cpu]; char error[2048]; bool started;
                if(!confirm_storage(window)) { sync_controls(); return 0; }
                if(GetFileAttributesA(draft.image)==INVALID_FILE_ATTRIBUTES && !app.smoke)
                    (void)desktop_build_image(window,&app.settings,&draft);
                do {
                    EnterCriticalSection(&app.lock); started=start_profile(cpu,&draft,error,sizeof error);
                    LeaveCriticalSection(&app.lock);
                    if(started || app.smoke) break;
                    MessageBoxA(window,error,"CPU switch failed; current session retained",MB_OK|MB_ICONERROR);
                } while(desktop_settings_dialog(window,&app.settings,cpu,&draft));
                EnterCriticalSection(&app.lock); if(started) save_settings(); sync_controls(); LeaveCriticalSection(&app.lock);
            }
            return 0;
        }
        if(LOWORD(wparam)==CMD_SETTINGS) {
            desktop_profile draft=app.settings.cpu[app.active]; char error[2048];
            if(desktop_settings_dialog(window,&app.settings,app.active,&draft) && confirm_storage(window)) {
                EnterCriticalSection(&app.lock);
                if(start_profile(app.active,&draft,error,sizeof error)) save_settings();
                else MessageBoxA(window,error,"Settings",MB_OK|MB_ICONERROR);
                sync_controls(); LeaveCriticalSection(&app.lock);
            }
            return 0;
        }
        EnterCriticalSection(&app.lock);
        if(LOWORD(wparam)==CMD_PAUSE) { app.paused=!app.paused; win_audio_clear(&app.audio); SetWindowTextA(app.pause_button,app.paused?"Resume":"Pause"); }
        if(LOWORD(wparam)==CMD_AUDIO_RETRY) {
            bool muted=app.audio.muted;
            win_audio_close(&app.audio); win_audio_open(&app.audio); app.audio.muted=muted;
        }
        if(LOWORD(wparam)==CMD_TURBO) { app.turbo=!app.turbo; app.settings.cpu[app.active].turbo=app.turbo; win_audio_clear(&app.audio); SetWindowTextA(app.turbo_button,app.turbo?"Turbo (muted)":"Real time"); save_settings(); }
        if(LOWORD(wparam)==CMD_MUTE) { app.audio.muted=!app.audio.muted; app.settings.cpu[app.active].muted=app.audio.muted; win_audio_clear(&app.audio); save_settings(); }
        if(LOWORD(wparam)==CMD_RESET) reset_machine();
        if(LOWORD(wparam)==CMD_PAD && HIWORD(wparam)==CBN_SELCHANGE) {
            desktop_release(); memset(app.pad_keys,0,sizeof app.pad_keys);
            app.keyboard_port=(unsigned)SendMessageA(app.pad_select,CB_GETCURSEL,0,0);
            app.settings.cpu[app.active].keyboard_port=app.keyboard_port; save_settings();
        }
        if(LOWORD(wparam)==CMD_SERIAL) {
            app.settings.cpu[app.active].serial=!app.settings.cpu[app.active].serial;
            sync_controls(); save_settings();
        }
        if(LOWORD(wparam)==CMD_INFO) {
            desktop_profile *p=&app.settings.cpu[app.active]; p->show_info=!p->show_info;
            SetWindowTextA(app.info_toggle,p->show_info?"- Hide information":"+ Show information");
            app.panel_sample_valid=false; app.info_scroll=0; arrange_windows(false);
            InvalidateRect(app.windows[PANEL],NULL,FALSE); save_settings();
        }
        if(LOWORD(wparam)==CMD_SPEED && HIWORD(wparam)==CBN_SELCHANGE) {
            unsigned index=(unsigned)SendMessageA(app.speed_select,CB_GETCURSEL,0,0);
            if(index<DESKTOP_SPEED_COUNT) {
                emu_result result;
                app.settings.cpu[app.active].mhz=desktop_speeds[index]; app.hz=(uint64_t)desktop_speeds[index]*1000000;
                result=emu_clock_init(&app.runner->clock,app.machine->now,EMU_TICKS_PER_SECOND,app.hz);
                if(result==EMU_OK) result=emu_clock_next(&app.runner->clock);
                if(result==EMU_OK) result=emu_scheduler_arm(&app.runner->scheduler,app.runner->cpu_event,app.runner->clock.next);
                if(result!=EMU_OK) app.fault=result;
                ++app.session_generation; save_settings();
            }
        }
        LeaveCriticalSection(&app.lock); return 0;
    case WM_SETFOCUS:InvalidateRect(window,NULL,FALSE);return 0;
    case WM_KILLFOCUS:
        if(kind==VIDEO) {
            if(GetCapture()==window) ReleaseCapture();
            EnterCriticalSection(&app.lock); desktop_release();
            memset(app.pad_keys,0,sizeof app.pad_keys); app.mouse_buttons=0; app.mouse_valid=false;
            LeaveCriticalSection(&app.lock);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if(kind==VIDEO && app.mouse_buttons) {
            EnterCriticalSection(&app.lock);
            (void)desktop_mouse(0,0,0); app.mouse_buttons=0; app.mouse_valid=false;
            LeaveCriticalSection(&app.lock);
        }
        return 0;
    case WM_KEYDOWN:case WM_SYSKEYDOWN:case WM_KEYUP:case WM_SYSKEYUP:
        if(kind==SERIAL && message==WM_KEYDOWN && (GetKeyState(VK_SHIFT)&0x8000)) {
            if(wparam==VK_PRIOR || wparam==VK_NEXT || wparam==VK_HOME || wparam==VK_END) {
                scroll_terminal(window,wparam==VK_HOME?10000:wparam==VK_END?-10000:wparam==VK_PRIOR?15:-15); return 0;
            }
        }
        if(kind==VIDEO) {
            bool extended,down=message==WM_KEYDOWN || message==WM_SYSKEYDOWN;
            uint8_t scan;
            /* Let Windows handle Alt+F4, including its normal session close. */
            if(wparam==VK_F4 && (lparam&(1L<<29))) break;
            EnterCriticalSection(&app.lock);
            if(!pad_key(wparam,lparam,down) && (scan=key_scan(wparam,lparam,&extended))!=0)
                (void)desktop_key(scan,extended,down);
            LeaveCriticalSection(&app.lock); return 0;
        }
        if(kind==SERIAL && message==WM_KEYDOWN && wparam=='V' && (GetKeyState(VK_CONTROL)&0x8000)) {
            EnterCriticalSection(&app.lock); paste_serial(window); LeaveCriticalSection(&app.lock); return 0;
        }
        break;
    case WM_CHAR:
        if(kind==SERIAL && wparam<128 && wparam!=22) {
            uint8_t value=(uint8_t)wparam;
            EnterCriticalSection(&app.lock); queue_serial(&value,1); LeaveCriticalSection(&app.lock);
        }
        return 0;
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        SetFocus(window);
        /* fall through */
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:case WM_MOUSEMOVE:
        if(kind==VIDEO && GetFocus()==window) {
            POINT point={GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam)};
            unsigned buttons=((wparam&MK_LBUTTON)?1:0)|((wparam&MK_RBUTTON)?2:0)|((wparam&MK_MBUTTON)?4:0);
            EnterCriticalSection(&app.lock);
            (void)desktop_mouse(app.mouse_valid?point.x-app.mouse.x:0,
                app.mouse_valid?app.mouse.y-point.y:0,(uint8_t)buttons);
            app.mouse=point; app.mouse_valid=true; app.mouse_buttons=buttons;
            LeaveCriticalSection(&app.lock);
            if(buttons) SetCapture(window); else if(GetCapture()==window) ReleaseCapture();
        }
        return 0;
    case WM_CLOSE:
        if(kind==SERIAL) {
            EnterCriticalSection(&app.lock); app.settings.cpu[app.active].serial=false;
            sync_controls(); save_settings(); LeaveCriticalSection(&app.lock); return 0;
        }
        if(!app.smoke && (!stop_recording(window) || !confirm_storage(window))) return 0;
        EnterCriticalSection(&app.lock); app.quit=true; LeaveCriticalSection(&app.lock);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(window,message,wparam,lparam);
}
static bool number(const char *value,uint64_t *result)
{
    char *end; unsigned long long n;
    if(!value[0] || value[0]=='-') return false;
    n=strtoull(value,&end,10); if(*end || !n || n>EMU_TICKS_PER_SECOND) return false;
    *result=(uint64_t)n; return true;
}
static void find_root(char *root)
{
    char candidate[DESKTOP_PATH_CAPACITY],probe[DESKTOP_PATH_CAPACITY*2]; unsigned i;
    GetCurrentDirectoryA(DESKTOP_PATH_CAPACITY,root);
    snprintf(probe,sizeof probe,"%s/scripts/build/create_sd_image.ps1",root);
    if(GetFileAttributesA(probe)!=INVALID_FILE_ATTRIBUTES) return;
    GetModuleFileNameA(NULL,candidate,sizeof candidate);
    for(i=0;i<8;++i) {
        char *slash=strrchr(candidate,'\\'); if(!slash) break; *slash=0;
        snprintf(probe,sizeof probe,"%s/scripts/build/create_sd_image.ps1",candidate);
        if(GetFileAttributesA(probe)!=INVALID_FILE_ATTRIBUTES) { snprintf(root,DESKTOP_PATH_CAPACITY,"%s",candidate); return; }
    }
}
int main(int argc,char **argv)
{
    const char *profile=NULL,*rom=NULL,*image=NULL,*settings_file=NULL;
    char root[DESKTOP_PATH_CAPACITY],default_settings[DESKTOP_PATH_CAPACITY*2],error[2048];
    desktop_profile initial; unsigned cpu; bool turbo_override=false;
    WNDCLASSA wc; MSG message; RECT work;
    int i,exit_code=1; HINSTANCE instance=GetModuleHandleA(NULL);
    bool have_runner=false,have_lock=false,have_period=false;
    memset(&app,0,sizeof app); memset(&message,0,sizeof message);
    for(i=1;i<argc;++i) {
        if(!strcmp(argv[i],"--turbo")) app.turbo=true;
        else if(!strcmp(argv[i],"--smoke-switch")) app.test_switch=true;
        else if(i+1<argc && !strcmp(argv[i],"--settings")) settings_file=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--machine")) profile=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--rom")) rom=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--sd-image")) image=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--cpu-hz")) { if(!number(argv[++i],&app.hz)) goto usage; }
        else if(i+1<argc && !strcmp(argv[i],"--smoke-test")) { app.smoke=true; app.turbo=true; app.report=argv[++i]; }
        else goto usage;
    }
    if(profile && !emu_board_find(profile)) goto usage;
    if(app.hz && (app.hz%1000000 || !desktop_speed_valid((unsigned)(app.hz/1000000)))) goto usage;
    find_root(root); snprintf(default_settings,sizeof default_settings,"%s/emulator/settings.local.ini",root);
    desktop_settings_load(&app.settings,root,settings_file?settings_file:default_settings);
    cpu=profile?(!strcmp(profile,"z80")?1u:0u):app.settings.selected;
    initial=app.settings.cpu[cpu]; turbo_override=app.turbo;
    if(app.hz) initial.mhz=(unsigned)(app.hz/1000000);
    if(rom) (void)desktop_resolve_path(".",rom,initial.rom);
    if(image) (void)desktop_resolve_path(".",image,initial.image);
    if(turbo_override) initial.turbo=true;
    if(app.smoke) initial.serial=true;
    win_audio_open(&app.audio);
    if(GetFileAttributesA(initial.image)==INVALID_FILE_ATTRIBUTES && !app.smoke)
        (void)desktop_build_image(NULL,&app.settings,&initial);
    while(!start_profile(cpu,&initial,error,sizeof error)) {
        if(app.smoke) goto failure;
        MessageBoxA(NULL,error,"Emulator settings",MB_OK|MB_ICONERROR);
        if(!desktop_settings_dialog(NULL,&app.settings,cpu,&initial)) goto cleanup;
    }
    have_runner=true;
    InitializeCriticalSection(&app.lock); have_lock=true;
    app.font=CreateFontA(-16,9,0,0,FW_NORMAL,FALSE,FALSE,FALSE,OEM_CHARSET,OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,FIXED_PITCH,"Consolas");
    app.xinput=LoadLibraryA("xinput9_1_0.dll");
    if(app.xinput) {
        FARPROC proc=GetProcAddress(app.xinput,"XInputGetState");
        /* Avoid converting function pointers through object pointers. */
        _Static_assert(sizeof proc==sizeof app.get_gamepad,"XInput pointer size");
        memcpy(&app.get_gamepad,&proc,sizeof proc);
    }
    memset(&wc,0,sizeof wc); wc.lpfnWndProc=window_proc; wc.hInstance=instance;
    wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="JRE8BOSDesktop";
    if(!RegisterClassA(&wc)) { snprintf(error,sizeof error,"Window class registration failed."); goto failure; }
    SystemParametersInfoA(SPI_GETWORKAREA,0,&work,0);
    for(i=0;i<WINDOW_COUNT;++i) {
        const char *titles[]={"JRE8BOS | VERA - keyboard / mouse / controllers","JRE8BOS | Serial terminal","JRE8BOS | System panel"};
        int x=work.left+12,y=work.top+12,w=660,h=530;
        if(i==SERIAL) { x+=670; w=750; h=600; }
        if(i==PANEL) { x+=1430; w=510; h=650; }
        if(x+w>work.right) x=work.right-w;
        if(y+h>work.bottom) y=work.bottom-h;
        app.windows[i]=CreateWindowExA(0,wc.lpszClassName,titles[i],WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|(i==PANEL?WS_VSCROLL:0),
            x,y,w,h,NULL,NULL,instance,(void *)(INT_PTR)i);
        if(!app.windows[i]) { snprintf(error,sizeof error,"Window creation failed."); goto failure; }
    }
    {
        HMENU menu=CreateMenu(),storage=CreatePopupMenu(),audio=CreatePopupMenu(),state=CreatePopupMenu(),input=CreatePopupMenu();
        AppendMenuA(storage,MF_STRING,CMD_SD_SAVE,"Save SD changes...");
        AppendMenuA(storage,MF_STRING,CMD_SD_LOAD,"Load SD changes...");
        AppendMenuA(storage,MF_STRING,CMD_SD_DISCARD,"Discard SD changes...");
        AppendMenuA(menu,MF_POPUP,(UINT_PTR)storage,"Storage");
        AppendMenuA(audio,MF_STRING,CMD_AUDIO_RETRY,"Reconnect audio");
        AppendMenuA(menu,MF_POPUP,(UINT_PTR)audio,"Audio"); SetMenu(app.windows[PANEL],menu);
        AppendMenuA(state,MF_STRING,CMD_STATE_SAVE,"Save snapshot...");
        AppendMenuA(state,MF_STRING,CMD_STATE_LOAD,"Load snapshot...");
        AppendMenuA(state,MF_STRING,CMD_STEP,"Step one instruction");
        AppendMenuA(state,MF_STRING,CMD_RECORD_START,"Record inputs...");
        AppendMenuA(state,MF_STRING,CMD_RECORD_STOP,"Stop and save recording");
        AppendMenuA(input,MF_STRING,CMD_BINDINGS,"Controller keys and buttons...");
        AppendMenuA(menu,MF_POPUP,(UINT_PTR)input,"Input");
        AppendMenuA(menu,MF_POPUP,(UINT_PTR)state,"State"); DrawMenuBar(app.windows[PANEL]);
    }
    app.pause_button=CreateWindowA("BUTTON","Pause",WS_VISIBLE|WS_CHILD|WS_TABSTOP,16,14,80,30,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_PAUSE,instance,NULL);
    CreateWindowA("BUTTON","Reset",WS_VISIBLE|WS_CHILD|WS_TABSTOP,104,14,80,30,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_RESET,instance,NULL);
    app.turbo_button=CreateWindowA("BUTTON",app.turbo?"Turbo (muted)":"Real time",WS_VISIBLE|WS_CHILD|WS_TABSTOP,192,14,125,30,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_TURBO,instance,NULL);
    app.pad_select=CreateWindowA("COMBOBOX","",WS_VISIBLE|WS_CHILD|CBS_DROPDOWNLIST,328,16,149,180,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_PAD,instance,NULL);
    { const char *choices[]={"Keyboard: PS/2","Keyboard: SNES 1","Keyboard: SNES 2","Keyboard: SNES 3","Keyboard: SNES 4"};
      for(i=0;i<5;++i) SendMessageA(app.pad_select,CB_ADDSTRING,0,(LPARAM)choices[i]); }
    SendMessageA(app.pad_select,CB_SETCURSEL,0,0);
    app.mute_toggle=CreateWindowA("BUTTON","Mute",WS_VISIBLE|WS_CHILD|BS_AUTOCHECKBOX,200,96,75,26,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_MUTE,instance,NULL);
    CreateWindowA("STATIC","CPU",WS_VISIBLE|WS_CHILD,16,61,30,20,app.windows[PANEL],NULL,instance,NULL);
    app.cpu_select=CreateWindowA("COMBOBOX","",WS_VISIBLE|WS_CHILD|CBS_DROPDOWNLIST,54,56,110,140,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_CPU,instance,NULL);
    SendMessageA(app.cpu_select,CB_ADDSTRING,0,(LPARAM)"W65C02S"); SendMessageA(app.cpu_select,CB_ADDSTRING,0,(LPARAM)"Z80");
    app.speed_select=CreateWindowA("COMBOBOX","",WS_VISIBLE|WS_CHILD|CBS_DROPDOWNLIST,176,56,100,220,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_SPEED,instance,NULL);
    for(i=0;i<DESKTOP_SPEED_COUNT;++i) {
        char label[32]; snprintf(label,sizeof label,"%u MHz",desktop_speeds[i]); SendMessageA(app.speed_select,CB_ADDSTRING,0,(LPARAM)label);
    }
    app.serial_toggle=CreateWindowA("BUTTON","Serial",WS_VISIBLE|WS_CHILD|BS_AUTOCHECKBOX,286,56,90,26,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_SERIAL,instance,NULL);
    CreateWindowA("BUTTON","Settings",WS_VISIBLE|WS_CHILD|WS_TABSTOP,380,54,97,28,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_SETTINGS,instance,NULL);
    app.info_toggle=CreateWindowA("BUTTON","- Hide information",WS_VISIBLE|WS_CHILD|WS_TABSTOP,16,94,168,28,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_INFO,instance,NULL);
    CreateWindowA("STATIC","MHz = CPU clock",WS_VISIBLE|WS_CHILD,286,100,191,20,app.windows[PANEL],NULL,instance,NULL);
    CreateWindowA("STATIC","Real time: selected MHz. Turbo: as fast as the PC allows.",WS_VISIBLE|WS_CHILD,
        16,130,461,20,app.windows[PANEL],NULL,instance,NULL);
    EnumChildWindows(app.windows[PANEL],control_font,(LPARAM)GetStockObject(DEFAULT_GUI_FONT));
    sync_controls();
    if(app.smoke) {
        unsigned original=app.active,other=1-app.active;
        SendMessageA(app.speed_select,CB_SETCURSEL,7,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
        if(app.hz!=20000000 || app.runner->cycles!=0) { snprintf(error,sizeof error,"Speed control failed."); goto failure; }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_SERIAL,0);
        if(app.settings.cpu[original].serial || IsWindowVisible(app.windows[SERIAL])) { snprintf(error,sizeof error,"Serial hide failed."); goto failure; }
        { RECT client,video,panel,decoration={0,0,0,0}; MONITORINFO monitor;
          memset(&monitor,0,sizeof monitor); monitor.cbSize=sizeof monitor;
          GetMonitorInfoA(MonitorFromWindow(app.windows[VIDEO],MONITOR_DEFAULTTONEAREST),&monitor);
          GetClientRect(app.windows[VIDEO],&client); GetWindowRect(app.windows[VIDEO],&video); GetWindowRect(app.windows[PANEL],&panel);
          AdjustWindowRectEx(&decoration,WS_OVERLAPPEDWINDOW,FALSE,0);
          if(panel.left!=video.right+12 || panel.top!=video.top || client.right>1280 || client.bottom>960) {
              snprintf(error,sizeof error,"VERA/panel layout is not side-by-side at up to 2x scale."); goto failure;
          }
          if(monitor.rcWork.right-monitor.rcWork.left>=1280+decoration.right-decoration.left+12+PANEL_WIDTH+24 &&
             monitor.rcWork.bottom-monitor.rcWork.top>=960+decoration.bottom-decoration.top+24 &&
             (client.right!=1280 || client.bottom!=960)) {
              snprintf(error,sizeof error,"VERA did not use 2x framebuffer size with sufficient space."); goto failure;
          } }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_SERIAL,0);
        SendMessageA(app.windows[SERIAL],WM_CLOSE,0,0);
        if(app.quit || app.settings.cpu[original].serial) { snprintf(error,sizeof error,"Closing serial must hide it."); goto failure; }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_SERIAL,0);
        { RECT video,panel,serial_rect,client;
          GetWindowRect(app.windows[VIDEO],&video); GetWindowRect(app.windows[PANEL],&panel); GetWindowRect(app.windows[SERIAL],&serial_rect);
          if(serial_rect.left!=video.left || serial_rect.top<video.bottom || serial_rect.top<panel.bottom ||
             serial_rect.bottom-serial_rect.top!=300) {
              snprintf(error,sizeof error,"Serial is not half height and below both windows."); goto failure;
          }
          SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_INFO,0); GetClientRect(app.windows[PANEL],&client);
          if(app.settings.cpu[original].show_info || client.bottom!=PANEL_COMPACT_HEIGHT) {
              snprintf(error,sizeof error,"Information section did not collapse."); goto failure;
          } }
        if(app.test_switch) {
            char saved_rom[DESKTOP_PATH_CAPACITY];
            app.machine->ram[0x2000]=0xa5;
            SendMessageA(app.cpu_select,CB_SETCURSEL,other,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_CPU,CBN_SELCHANGE),0);
            if(app.active!=other || app.hz!=10000000 || app.machine->ram[0x2000] || app.runner->cycles || !app.settings.cpu[other].show_info) {
                snprintf(error,sizeof error,"CPU switch did not start a fresh 10 MHz session."); goto failure;
            }
            SendMessageA(app.speed_select,CB_SETCURSEL,3,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
            SendMessageA(app.cpu_select,CB_SETCURSEL,original,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_CPU,CBN_SELCHANGE),0);
            if(app.active!=original || app.hz!=20000000 || !app.settings.cpu[original].serial || app.settings.cpu[other].mhz!=8 || app.settings.cpu[original].show_info) {
                snprintf(error,sizeof error,"Per-CPU clock/serial settings were not restored."); goto failure;
            }
            snprintf(saved_rom,sizeof saved_rom,"%s",app.settings.cpu[other].rom);
            snprintf(app.settings.cpu[other].rom,sizeof app.settings.cpu[other].rom,"%s/missing-cpu-switch-test.bin",root);
            SendMessageA(app.cpu_select,CB_SETCURSEL,other,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_CPU,CBN_SELCHANGE),0);
            snprintf(app.settings.cpu[other].rom,sizeof app.settings.cpu[other].rom,"%s",saved_rom);
            if(app.active!=original || app.hz!=20000000) { snprintf(error,sizeof error,"Failed switch replaced the running session."); goto failure; }
        }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_INFO,0);
        SendMessageA(app.speed_select,CB_SETCURSEL,4,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_PAUSE,0);
        if(!app.paused) { snprintf(error,sizeof error,"Pause control failed."); goto failure; }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_PAUSE,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_TURBO,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_TURBO,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_MUTE,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_MUTE,0);
        SendMessageA(app.windows[VIDEO],WM_KEYDOWN,VK_CONTROL,0);
        SendMessageA(app.windows[VIDEO],WM_KEYDOWN,VK_F1,0);
        SendMessageA(app.windows[VIDEO],WM_KILLFOCUS,0,0);
        if(app.paused || !app.turbo || app.audio.muted || app.input.held[0x14] || app.input.held[5]) {
            snprintf(error,sizeof error,"Desktop controls or focus releases failed."); goto failure;
        }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_RESET,0);
        if(app.fault!=EMU_OK || app.runner->cycles!=0 || app.input.firmware!=app.machine->gpio.adapter.enabled) {
            snprintf(error,sizeof error,"Reset control failed."); goto failure;
        }
    }
    for(i=0;i<WINDOW_COUNT;++i) {
        if(i!=SERIAL || app.settings.cpu[app.active].serial) ShowWindow(app.windows[i],app.smoke?SW_SHOWNOACTIVATE:SW_SHOW);
        UpdateWindow(app.windows[i]);
    }
    if(app.smoke) {
        unsigned paints;
        app.paused=true; app.panel_deadline=0;
        SendMessageA(app.windows[PANEL],WM_TIMER,1,0); UpdateWindow(app.windows[PANEL]);
        paints=app.paints[PANEL];
        for(i=0;i<8;++i) {
            app.panel_deadline=0; SendMessageA(app.windows[PANEL],WM_TIMER,1,0); UpdateWindow(app.windows[PANEL]);
        }
        if(app.paints[PANEL]!=paints || !(GetWindowLongPtrA(app.windows[PANEL],GWL_STYLE)&WS_CLIPCHILDREN)) {
            snprintf(error,sizeof error,"Unchanged paused panel was repainted or controls are not clipped."); goto failure;
        }
        /* Running updates must invalidate only the live panel area. */
        { RECT dirty;
          ++app.machine->vera.card.reads; app.panel_deadline=0;
          SendMessageA(app.windows[PANEL],WM_TIMER,1,0);
          if(!GetUpdateRect(app.windows[PANEL],&dirty,FALSE) || dirty.top<PANEL_LIVE_TOP) {
              snprintf(error,sizeof error,"Panel refresh touched the settings controls."); goto failure;
          }
          --app.machine->vera.card.reads; UpdateWindow(app.windows[PANEL]); }
        app.paused=false; app.panel_sample_valid=false;
    }
    if(!app.smoke) { SetFocus(app.windows[VIDEO]); save_settings(); }
    if(!SetTimer(app.windows[PANEL],1,33,NULL)) { snprintf(error,sizeof error,"Desktop timer creation failed."); goto failure; }
    have_period=timeBeginPeriod(1)==TIMERR_NOERROR;
    app.worker=CreateThread(NULL,0,emulate,NULL,0,NULL);
    if(!app.worker) { snprintf(error,sizeof error,"Emulation thread creation failed."); goto failure; }
    while(GetMessageA(&message,NULL,0,0)>0) { TranslateMessage(&message); DispatchMessageA(&message); }
    exit_code=(int)message.wParam; goto cleanup;
usage:
    snprintf(error,sizeof error,"Usage: jre8emu-desktop [--machine 6502|z80] [--rom FILE] [--sd-image FILE] [--cpu-hz HZ] [--turbo] [--settings FILE]\nCPU MHz: 1,2,4,8,10,12,16,20. Default 10 MHz. Settings are saved per CPU.");
failure:
    if(!app.smoke) MessageBoxA(NULL,error,"JRE8BOS emulator",MB_OK|MB_ICONERROR);
    else if(app.report) { FILE *f=fopen(app.report,"wx"); if(f) { fprintf(f,"FAIL: %s\n",error); fclose(f); } }
cleanup:
    if(app.worker) {
        EnterCriticalSection(&app.lock); app.quit=true; LeaveCriticalSection(&app.lock);
        WaitForSingleObject(app.worker,INFINITE); CloseHandle(app.worker);
    }
    for(i=0;i<WINDOW_COUNT;++i) if(app.windows[i]) DestroyWindow(app.windows[i]);
    for(i=0;i<WINDOW_COUNT;++i) release_buffer(&app.buffers[i]);
    if(app.font) DeleteObject(app.font);
    win_audio_close(&app.audio);
    emu_replay_free(&app.record);
    if(app.xinput) FreeLibrary(app.xinput);
    if(have_period) timeEndPeriod(1);
    if(have_lock) DeleteCriticalSection(&app.lock);
    if(have_runner) { emu_runner_destroy(app.runner); free(app.runner); }
    if(app.machine) { emu_machine_destroy(app.machine); free(app.machine); }
    return exit_code;
}
