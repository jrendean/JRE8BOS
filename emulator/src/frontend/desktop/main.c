#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <xinput.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include "jre8emu/video.h"
#include "jre8emu/host_input.h"
#include "audio_win32.h"
#include "settings.h"

enum { VIDEO, SERIAL, PANEL, WINDOW_COUNT, CMD_PAUSE=100, CMD_RESET, CMD_TURBO, CMD_PAD, CMD_MUTE,
       CMD_CPU,CMD_SPEED,CMD_SERIAL,CMD_SETTINGS };
typedef DWORD (WINAPI *get_gamepad_fn)(DWORD,XINPUT_STATE *);
typedef struct {
    CRITICAL_SECTION lock;
    HANDLE worker;
    emu_machine *machine;
    emu_runner *runner;
    emu_host_input input;
    win_audio audio;
    desktop_settings settings;
    unsigned active,session_generation;
    HWND windows[WINDOW_COUNT],pause_button,turbo_button,pad_select;
    HWND cpu_select,speed_select,serial_toggle,mute_toggle;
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
    char cells[30][80],raw[65536];
    unsigned row,col,escape,params[4],param,raw_count;
    uint32_t frame[EMU_VIDEO_WIDTH*EMU_VIDEO_HEIGHT];
    unsigned paints[WINDOW_COUNT];
    const char *report;
} desktop;
static desktop app;
static void sync_controls(void);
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

static void clear_terminal(void)
{ memset(app.cells,' ',sizeof app.cells); app.row=app.col=0; }
static void newline(void)
{
    app.col=0;
    if(++app.row==30) {
        memmove(app.cells,app.cells+1,29*80); memset(app.cells[29],' ',80); app.row=29;
    }
}
static void terminal_byte(void *context,emu_tick tick,uint8_t ch)
{
    unsigned n;
    (void)context; (void)tick;
    if(app.raw_count<sizeof app.raw-1) app.raw[app.raw_count++]=(char)ch;
    app.dirty=true;
    if(app.escape==1) {
        app.escape=ch=='['?2:0; memset(app.params,0,sizeof app.params); app.param=0; return;
    }
    if(app.escape==2) {
        if(ch>='0'&&ch<='9') { app.params[app.param]=(app.params[app.param]*10+ch-'0')%10000; return; }
        if(ch==';') { if(app.param<3) ++app.param; return; }
        n=app.params[0]?app.params[0]:1;
        if(ch=='H'||ch=='f') {
            app.row=app.params[0]?app.params[0]-1:0; app.col=app.params[1]?app.params[1]-1:0;
        } else if(ch=='J' && (app.params[0]==2 || app.params[0]==3)) clear_terminal();
        else if(ch=='K') memset(app.cells[app.row]+app.col,' ',80-app.col);
        else if(ch=='A') app.row=app.row>n?app.row-n:0;
        else if(ch=='B') app.row+=n;
        else if(ch=='C') app.col+=n;
        else if(ch=='D') app.col=app.col>n?app.col-n:0;
        if(app.row>29) app.row=29;
        if(app.col>79) app.col=79;
        app.escape=0; return;
    }
    if(ch==27) app.escape=1;
    else if(ch=='\r') app.col=0;
    else if(ch=='\n') newline();
    else if(ch=='\b') { if(app.col) --app.col; }
    else if(ch=='\t') { app.col=(app.col+8)&~7u; if(app.col>=80) newline(); }
    else if(ch>=32) {
        app.cells[app.row][app.col++]=(char)ch;
        if(app.col==80) newline();
    }
}
static void queue_serial(const uint8_t *bytes,unsigned count)
{
    emu_result result=emu_uart_queue_input(&app.machine->uart,bytes,count,app.machine->now);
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
    emu_host_release(&app.input);
    memset(&app.input,0,sizeof app.input);
    memset(app.pad_keys,0,sizeof app.pad_keys); app.mouse_valid=false; app.mouse_buttons=0;
    emu_runner_destroy(app.runner);
    emu_machine_reset(app.machine);
    app.fault=emu_runner_init(app.runner,app.machine,app.hz);
    app.machine->uart.output=terminal_byte;
    win_audio_clear(&app.audio);
    clear_terminal(); memset(app.raw,0,sizeof app.raw); app.raw_count=0; app.escape=0; app.dirty=true;
    ++app.session_generation;
}
/* Validate a candidate before replacing the current session. The runner stays
 * at its allocated address: scheduler callbacks hold a pointer to that runner. */
static bool start_profile(unsigned cpu,const desktop_profile *p,char *error,size_t capacity)
{
    emu_machine *machine=malloc(sizeof *machine); emu_runner *runner=malloc(sizeof *runner);
    emu_result result; const emu_board *board=emu_board_find(desktop_cpu_names[cpu]);
    if(!machine || !runner) { free(machine); free(runner); snprintf(error,capacity,"Cannot allocate an emulator session."); return false; }
    emu_machine_init(machine,board);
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
    app.mouse_valid=false; app.mouse_buttons=0; app.sent_test=false; app.test_stage=0;
    machine->uart.output=terminal_byte; machine->vera.audio.output=audio_sample;
    win_audio_clear(&app.audio); clear_terminal(); memset(app.raw,0,sizeof app.raw);
    app.raw_count=0; app.escape=0; app.dirty=true; ++app.session_generation;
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
    SetWindowTextA(app.turbo_button,app.turbo?"Speed: turbo":"Speed: 1x");
    ShowWindow(app.windows[SERIAL],p->serial?SW_SHOWNOACTIVATE:SW_HIDE);
    InvalidateRect(app.windows[PANEL],NULL,FALSE); InvalidateRect(app.windows[VIDEO],NULL,FALSE);
}
static void text(HDC dc,int x,int y,const char *value)
{ TextOutA(dc,x,y,value,(int)strlen(value)); }
static void paint_panel(HDC dc)
{
    char line[256]; unsigned i,j; emu_cpu_state state=emu_cpu_inspect(app.runner->cpu);
    static const unsigned rows[]={0,0x40,0x14,0x54};
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(224,230,238));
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
    text(dc,16,185,"LCD 20 x 4 (geometry provisional)");
    { RECT area={16,210,402,304}; HBRUSH b=CreateSolidBrush(RGB(25,48,34)); FillRect(dc,&area,b); DeleteObject(b); }
    SetTextColor(dc,RGB(172,232,140));
    for(i=0;i<4;++i) for(j=0;j<20;++j) {
        unsigned ch=app.machine->gpio.lcd_ddram[rows[i]+j]; char c=(char)(ch<32?'?':ch);
        if(!(app.machine->gpio.lcd_display&4)) c=' ';
        if(ch<16 && (app.machine->gpio.lcd_display&4)) {
            unsigned gx,gy; HBRUSH dot=CreateSolidBrush(RGB(172,232,140));
            for(gy=0;gy<8;++gy) for(gx=0;gx<5;++gx)
                if(app.machine->gpio.lcd_cgram[(ch&7)*8+gy]&(16u>>gx)) {
                    RECT pixel={24+(LONG)j*18+(LONG)gx*2,216+(LONG)i*20+(LONG)gy*2,
                        26+(LONG)j*18+(LONG)gx*2,218+(LONG)i*20+(LONG)gy*2};
                    FillRect(dc,&pixel,dot);
                }
            DeleteObject(dot);
        } else TextOutA(dc,24+(int)j*18,216+(int)i*20,&c,1);
    }
    SetTextColor(dc,RGB(224,230,238));
    snprintf(line,sizeof line,"SD reads %" PRIu64 " | writes %" PRIu64 " (volatile)",
        app.machine->vera.card.reads,app.machine->vera.card.writes); text(dc,16,322,line);
    snprintf(line,sizeof line,"Input pending %u | overflow %" PRIu64,app.input.count,app.input.overflow); text(dc,16,346,line);
    text(dc,16,374,"VERA focus: keyboard/mouse + 4 XInput pads");
    text(dc,16,398,"Keyboard pad: arrows, Z/X, A/S, Q/W");
    text(dc,16,422,"Enter = Start; right Shift = Select");
    text(dc,16,450,"Serial focus: type or Ctrl+V to paste");
    snprintf(line,sizeof line,"Audio: %s | dropped %" PRIu64,
        app.audio.error!=MMSYSERR_NOERROR?"unavailable":app.audio.muted?"muted":app.turbo?"muted in turbo":"speakers",
        app.audio.dropped); text(dc,16,474,line);
    if(app.fault!=EMU_OK) {
        snprintf(line,sizeof line,"Stopped at %04" PRIX32 ": %s",app.runner->last.bus.address,emu_result_name(app.fault));
        SetTextColor(dc,RGB(255,166,96)); text(dc,16,502,line);
    }
}
static void draw_window(HWND window,unsigned kind,HDC dc)
{
    RECT area;
    GetClientRect(window,&area);
    { HBRUSH b=CreateSolidBrush(kind==SERIAL?RGB(9,15,22):RGB(22,29,39)); FillRect(dc,&area,b); DeleteObject(b); }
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
        unsigned row; SetBkColor(dc,RGB(9,15,22)); SetTextColor(dc,RGB(201,221,225));
        for(row=0;row<30;++row) TextOutA(dc,10,8+(int)row*18,app.cells[row],80);
        if(GetFocus()==window) {
            RECT cursor={10+(LONG)app.col*9,24+(LONG)app.row*18,19+(LONG)app.col*9,26+(LONG)app.row*18};
            FillRect(dc,&cursor,(HBRUSH)GetStockObject(WHITE_BRUSH));
        }
    } else {
        int saved=SaveDC(dc); SetViewportOrgEx(dc,0,44,NULL); paint_panel(dc); RestoreDC(dc,saved);
    }
    ++app.paints[kind];
    LeaveCriticalSection(&app.lock);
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
{
    return (uint16_t)((app.pad_keys['Z']?1:0)|(app.pad_keys['A']?2:0)|
        (app.pad_keys[VK_RSHIFT]?4:0)|(app.pad_keys[VK_RETURN]?8:0)|
        (app.pad_keys[VK_UP]?16:0)|(app.pad_keys[VK_DOWN]?32:0)|
        (app.pad_keys[VK_LEFT]?64:0)|(app.pad_keys[VK_RIGHT]?128:0)|
        (app.pad_keys['X']?256:0)|(app.pad_keys['S']?512:0)|
        (app.pad_keys['Q']?1024:0)|(app.pad_keys['W']?2048:0));
}
static bool pad_key(WPARAM vk,LPARAM flags,bool down)
{
    unsigned key=(unsigned)vk;
    if(vk==VK_SHIFT) key=((flags>>16)&255)==0x36?VK_RSHIFT:VK_LSHIFT;
    if(!app.keyboard_port || key>=256) return false;
    switch(key) {
    case 'Z':case 'X':case 'A':case 'S':case 'Q':case 'W':case VK_RSHIFT:
    case VK_RETURN:case VK_UP:case VK_DOWN:case VK_LEFT:case VK_RIGHT:
        app.pad_keys[key]=down; return true;
    default:return false;
    }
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
        if(focused && app.keyboard_port==i+1) mask|=keyboard_pad();
        (void)emu_host_snes(&app.input,i,mask);
    }
}
static void finish_smoke(void)
{
    FILE *file; bool success; unsigned i;
    uint32_t first=app.frame[0]; bool visible=false;
    for(i=1;i<640*480;++i) if(app.frame[i]!=first) { visible=true; break; }
    success=app.fault==EMU_OK && app.sent_test && app.test_stage==2 && strstr(app.raw,"5 entries") &&
        strstr(strstr(app.raw,"5 entries")+9,"5 entries") &&
        strstr(app.raw,"SYSTEM.BIN") && visible && app.paints[0] && app.paints[1] && app.paints[2];
    success=save_preview(app.windows[VIDEO],VIDEO,"vera") && success;
    success=save_preview(app.windows[SERIAL],SERIAL,"serial") && success;
    success=save_preview(app.windows[PANEL],PANEL,"panel") && success;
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
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(window,&ps);
        draw_window(window,kind,dc); EndPaint(window,&ps); return 0;
    }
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
        if(app.smoke && app.test_stage==1 && strstr(app.raw,"5 entries")) {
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
        if(app.dirty) { InvalidateRect(app.windows[SERIAL],NULL,FALSE); app.dirty=false; }
        LeaveCriticalSection(&app.lock);
        InvalidateRect(app.windows[VIDEO],NULL,FALSE);
        InvalidateRect(app.windows[PANEL],NULL,FALSE);
        return 0;
    case WM_COMMAND:
        if(LOWORD(wparam)==CMD_CPU && HIWORD(wparam)==CBN_SELCHANGE) {
            unsigned cpu=(unsigned)SendMessageA(app.cpu_select,CB_GETCURSEL,0,0);
            if(cpu<DESKTOP_CPU_COUNT && cpu!=app.active) {
                desktop_profile draft=app.settings.cpu[cpu]; char error[2048]; bool started;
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
            if(desktop_settings_dialog(window,&app.settings,app.active,&draft)) {
                EnterCriticalSection(&app.lock);
                if(start_profile(app.active,&draft,error,sizeof error)) save_settings();
                else MessageBoxA(window,error,"Settings",MB_OK|MB_ICONERROR);
                sync_controls(); LeaveCriticalSection(&app.lock);
            }
            return 0;
        }
        EnterCriticalSection(&app.lock);
        if(LOWORD(wparam)==CMD_PAUSE) { app.paused=!app.paused; win_audio_clear(&app.audio); SetWindowTextA(app.pause_button,app.paused?"Resume":"Pause"); }
        if(LOWORD(wparam)==CMD_TURBO) { app.turbo=!app.turbo; app.settings.cpu[app.active].turbo=app.turbo; win_audio_clear(&app.audio); SetWindowTextA(app.turbo_button,app.turbo?"Speed: turbo":"Speed: 1x"); save_settings(); }
        if(LOWORD(wparam)==CMD_MUTE) { app.audio.muted=!app.audio.muted; app.settings.cpu[app.active].muted=app.audio.muted; win_audio_clear(&app.audio); save_settings(); }
        if(LOWORD(wparam)==CMD_RESET) reset_machine();
        if(LOWORD(wparam)==CMD_PAD && HIWORD(wparam)==CBN_SELCHANGE) {
            emu_host_release(&app.input); memset(app.pad_keys,0,sizeof app.pad_keys);
            app.keyboard_port=(unsigned)SendMessageA(app.pad_select,CB_GETCURSEL,0,0);
            app.settings.cpu[app.active].keyboard_port=app.keyboard_port; save_settings();
        }
        if(LOWORD(wparam)==CMD_SERIAL) {
            app.settings.cpu[app.active].serial=!app.settings.cpu[app.active].serial;
            sync_controls(); save_settings();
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
            EnterCriticalSection(&app.lock); emu_host_release(&app.input);
            memset(app.pad_keys,0,sizeof app.pad_keys); app.mouse_buttons=0; app.mouse_valid=false;
            LeaveCriticalSection(&app.lock);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if(kind==VIDEO && app.mouse_buttons) {
            EnterCriticalSection(&app.lock);
            (void)emu_host_mouse(&app.input,0,0,0); app.mouse_buttons=0; app.mouse_valid=false;
            LeaveCriticalSection(&app.lock);
        }
        return 0;
    case WM_KEYDOWN:case WM_SYSKEYDOWN:case WM_KEYUP:case WM_SYSKEYUP:
        if(kind==VIDEO) {
            bool extended,down=message==WM_KEYDOWN || message==WM_SYSKEYDOWN;
            uint8_t scan;
            /* Let Windows handle Alt+F4, including its normal session close. */
            if(wparam==VK_F4 && (lparam&(1L<<29))) break;
            EnterCriticalSection(&app.lock);
            if(!pad_key(wparam,lparam,down) && (scan=key_scan(wparam,lparam,&extended))!=0)
                (void)emu_host_key(&app.input,scan,extended,down);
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
            (void)emu_host_mouse(&app.input,app.mouse_valid?point.x-app.mouse.x:0,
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
    snprintf(probe,sizeof probe,"%s/scripts/create_sd_image.ps1",root);
    if(GetFileAttributesA(probe)!=INVALID_FILE_ATTRIBUTES) return;
    GetModuleFileNameA(NULL,candidate,sizeof candidate);
    for(i=0;i<8;++i) {
        char *slash=strrchr(candidate,'\\'); if(!slash) break; *slash=0;
        snprintf(probe,sizeof probe,"%s/scripts/create_sd_image.ps1",candidate);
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
    if(rom) GetFullPathNameA(rom,sizeof initial.rom,initial.rom,NULL);
    if(image) GetFullPathNameA(image,sizeof initial.image,initial.image,NULL);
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
        app.windows[i]=CreateWindowExA(0,wc.lpszClassName,titles[i],WS_OVERLAPPEDWINDOW,
            x,y,w,h,NULL,NULL,instance,(void *)(INT_PTR)i);
        if(!app.windows[i]) { snprintf(error,sizeof error,"Window creation failed."); goto failure; }
    }
    app.pause_button=CreateWindowA("BUTTON","Pause",WS_VISIBLE|WS_CHILD|WS_TABSTOP,16,14,80,30,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_PAUSE,instance,NULL);
    CreateWindowA("BUTTON","Reset",WS_VISIBLE|WS_CHILD|WS_TABSTOP,104,14,80,30,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_RESET,instance,NULL);
    app.turbo_button=CreateWindowA("BUTTON",app.turbo?"Speed: turbo":"Speed: 1x",WS_VISIBLE|WS_CHILD|WS_TABSTOP,192,14,112,30,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_TURBO,instance,NULL);
    app.pad_select=CreateWindowA("COMBOBOX","",WS_VISIBLE|WS_CHILD|CBS_DROPDOWNLIST,314,16,163,180,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_PAD,instance,NULL);
    { const char *choices[]={"Keyboard: PS/2","Keyboard: SNES 1","Keyboard: SNES 2","Keyboard: SNES 3","Keyboard: SNES 4"};
      for(i=0;i<5;++i) SendMessageA(app.pad_select,CB_ADDSTRING,0,(LPARAM)choices[i]); }
    SendMessageA(app.pad_select,CB_SETCURSEL,0,0);
    app.mute_toggle=CreateWindowA("BUTTON","Mute",WS_VISIBLE|WS_CHILD|BS_AUTOCHECKBOX,410,512,65,24,
        app.windows[PANEL],(HMENU)(INT_PTR)CMD_MUTE,instance,NULL);
    CreateWindowA("STATIC","CPU",WS_VISIBLE|WS_CHILD,16,60,35,20,app.windows[PANEL],NULL,instance,NULL);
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
    sync_controls();
    if(app.smoke) {
        unsigned original=app.active,other=1-app.active;
        SendMessageA(app.speed_select,CB_SETCURSEL,7,0);
        SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
        if(app.hz!=20000000 || app.runner->cycles!=0) { snprintf(error,sizeof error,"Speed control failed."); goto failure; }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_SERIAL,0);
        if(app.settings.cpu[original].serial || IsWindowVisible(app.windows[SERIAL])) { snprintf(error,sizeof error,"Serial hide failed."); goto failure; }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_SERIAL,0);
        SendMessageA(app.windows[SERIAL],WM_CLOSE,0,0);
        if(app.quit || app.settings.cpu[original].serial) { snprintf(error,sizeof error,"Closing serial must hide it."); goto failure; }
        SendMessageA(app.windows[PANEL],WM_COMMAND,CMD_SERIAL,0);
        if(app.test_switch) {
            char saved_rom[DESKTOP_PATH_CAPACITY];
            app.machine->ram[0x2000]=0xa5;
            SendMessageA(app.cpu_select,CB_SETCURSEL,other,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_CPU,CBN_SELCHANGE),0);
            if(app.active!=other || app.hz!=10000000 || app.machine->ram[0x2000] || app.runner->cycles) {
                snprintf(error,sizeof error,"CPU switch did not start a fresh 10 MHz session."); goto failure;
            }
            SendMessageA(app.speed_select,CB_SETCURSEL,3,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_SPEED,CBN_SELCHANGE),0);
            SendMessageA(app.cpu_select,CB_SETCURSEL,original,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_CPU,CBN_SELCHANGE),0);
            if(app.active!=original || app.hz!=20000000 || !app.settings.cpu[original].serial || app.settings.cpu[other].mhz!=8) {
                snprintf(error,sizeof error,"Per-CPU clock/serial settings were not restored."); goto failure;
            }
            snprintf(saved_rom,sizeof saved_rom,"%s",app.settings.cpu[other].rom);
            snprintf(app.settings.cpu[other].rom,sizeof app.settings.cpu[other].rom,"%s/missing-cpu-switch-test.bin",root);
            SendMessageA(app.cpu_select,CB_SETCURSEL,other,0);
            SendMessageA(app.windows[PANEL],WM_COMMAND,MAKEWPARAM(CMD_CPU,CBN_SELCHANGE),0);
            snprintf(app.settings.cpu[other].rom,sizeof app.settings.cpu[other].rom,"%s",saved_rom);
            if(app.active!=original || app.hz!=20000000) { snprintf(error,sizeof error,"Failed switch replaced the running session."); goto failure; }
        }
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
        if(app.fault!=EMU_OK || app.runner->cycles!=0) { snprintf(error,sizeof error,"Reset control failed."); goto failure; }
    }
    for(i=0;i<WINDOW_COUNT;++i) {
        if(i!=SERIAL || app.settings.cpu[app.active].serial) ShowWindow(app.windows[i],app.smoke?SW_SHOWNOACTIVATE:SW_SHOW);
        UpdateWindow(app.windows[i]);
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
    if(app.font) DeleteObject(app.font);
    win_audio_close(&app.audio);
    if(app.xinput) FreeLibrary(app.xinput);
    if(have_period) timeEndPeriod(1);
    if(have_lock) DeleteCriticalSection(&app.lock);
    if(have_runner) { emu_runner_destroy(app.runner); free(app.runner); }
    if(app.machine) { emu_machine_destroy(app.machine); free(app.machine); }
    return exit_code;
}
