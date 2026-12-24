#include "app_common.h"
#include "app_file_picker.h"
#include "app_terminal.h"
#include "app_pointer.h"
#include <string.h>
/* Original bounded text dialog. Only directory/page/filter changes repaint
 * the panel; moving a selection rewrites its two affected rows. Mouse motion
 * uses the same clamped input helper as native games, not another driver. */
#define LEFT 12
#define TOP 3
#define WIDTH 54
#define FIRST 6
static app_picker_model model;
static char line[WIDTH+1],output[OS_PATH_MAX];
static unsigned int mouse_x,mouse_y;
static unsigned char buttons;
static void row(unsigned char y,const char* text,unsigned char selected) {
    unsigned char i=0;
    app_terminal_style(selected?0x61:0xC0);app_terminal_goto(LEFT,y);
    while(i<WIDTH) {app_terminal_putc(text[i]?text[i]:' ');if(!text[i]) break;++i;}
    while(++i<WIDTH) app_terminal_putc(' ');
}
static void entry(unsigned char i) {
    strcpy(line,"  ");
    if(i<model.count) {
        line[0]=i==model.selected?'>':' ';
        strcat(line,model.entries[i].name);
        if(model.entries[i].directory) strcat(line,"/");
    }
    row(FIRST+i,line,(unsigned char)(i==model.selected && i<model.count));
}
static void panel(void) {
    unsigned char i;
    row(TOP,"+------------------- Open file ----------------------+",0);
    strcpy(line," A:/");strcat(line,model.directory);row(TOP+1,line,0);
    strcpy(line," Filter: ");
    if(!model.all && model.pattern[0]) strcat(line,model.pattern);else strcat(line,"*");
    strcat(line,"   Tab: toggle all");row(TOP+2,line,0);
    for(i=0;i<APP_PICKER_ROWS;++i) entry(i);
    if(model.error!=FAT_OK) row(18," Cannot read path / path too long; Backspace: parent",0);
    else if(!model.count) row(18," No matching files",0);
    else if(model.more) row(18," More: Right/N    Previous: Left/P",0);
    else row(18," End of directory    Previous: Left/P",0);
    row(19," Up/Down: choose  Enter/click: open",0);
    row(20," Backspace: parent  /: root  Esc/Ctrl-C: cancel",0);
    row(21,"+----------------------------------------------------+",0);
}
static void page(unsigned char next) {
    if(next) {if(!model.more || model.offset>65535U-APP_PICKER_ROWS) return;model.offset+=APP_PICKER_ROWS;}
    else {if(!model.offset) return;model.offset-=APP_PICKER_ROWS;}
    app_picker_page(&model);panel();
}
static void move(unsigned char down) {
    unsigned char old=model.selected;
    if(!model.count) return;
    if(down) {
        if(old+1==model.count) {page(1);return;}
        ++model.selected;
    } else {
        if(!old) {page(0);return;}
        --model.selected;
    }
    entry(old);entry(model.selected);
}
static unsigned char select_file(char* path,const char* pattern,unsigned char standalone) {
    os_input_event_t event;unsigned char result=APP_PICKER_CANCELLED,entered,old;
    int key;
    mouse_x=LEFT*8;mouse_y=FIRST*16;buttons=0;
    /* Even a missing starting folder remains navigable through parent/root. */
    if(!app_picker_start(&model,path,pattern) && model.error==FAT_OK) return APP_PICKER_ERROR;
    if(standalone==APP_PICKER_STANDALONE) app_terminal_begin();
    panel();
    for(;;) {
        if(!app_input_poll(&event)) continue;
        key=-1;
        if(event.device==INPUT_ADAPTER_DEV_KEYBOARD) {
            if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR) key=event.value_lo;
            else if(event.type==INPUT_ADAPTER_MSG_KEY_NAV) {
                if(event.value_lo==INPUT_ADAPTER_KEY_UP) key='k';
                else if(event.value_lo==INPUT_ADAPTER_KEY_DOWN) key='j';
                else if(event.value_lo==INPUT_ADAPTER_KEY_LEFT) key='p';
                else if(event.value_lo==INPUT_ADAPTER_KEY_RIGHT) key='n';
            }
        } else if(event.device==INPUT_ADAPTER_DEV_MOUSE) {
            if(event.type==INPUT_ADAPTER_MSG_MOUSE_MOVE) {
                mouse_x=app_pointer_axis(mouse_x,(int)(signed char)event.value_lo,623);
                mouse_y=app_pointer_axis(mouse_y,-(int)(signed char)event.value_hi,383);
                if(mouse_x/8>=LEFT && mouse_x/8<LEFT+WIDTH &&
                   mouse_y/16>=FIRST && mouse_y/16<FIRST+model.count) {
                    old=model.selected;model.selected=(unsigned char)(mouse_y/16-FIRST);
                    if(old!=model.selected) {entry(old);entry(model.selected);}
                }
            } else if(event.type==INPUT_ADAPTER_MSG_MOUSE_WHEEL) {
                if(event.value_lo) move((unsigned char)((signed char)event.value_lo<0));
            } else if(event.type==INPUT_ADAPTER_MSG_MOUSE_BTN) {
                if((event.value_lo&1) && !(buttons&1) && mouse_x/8>=LEFT && mouse_x/8<LEFT+WIDTH &&
                   mouse_y/16>=FIRST && mouse_y/16<FIRST+model.count) {
                    old=model.selected;model.selected=(unsigned char)(mouse_y/16-FIRST);
                    entry(old);entry(model.selected);key='\r';
                }
                buttons=event.value_lo;
            }
        }
        if(key==27 || key==3) break;
        if(key=='j') move(1);
        else if(key=='k') move(0);
        else if(key=='n') page(1);
        else if(key=='p') page(0);
        else if(key==8 || key==127) {app_picker_parent(&model);panel();}
        else if(key=='/') {model.directory[0]=0;model.offset=0;app_picker_page(&model);panel();}
        else if(key=='\t') {model.all^=1;model.offset=0;app_picker_page(&model);panel();}
        else if(key=='\r') {
            entered=app_picker_enter(&model,output);
            if(entered==2) {strcpy(path,output);result=APP_PICKER_SELECTED;break;}
            panel();
        }
    }
    if(standalone==APP_PICKER_STANDALONE) app_terminal_end();
    else if(standalone==APP_PICKER_PLAIN) {
        /* VI mirrors ordinary OS text, so restore ANSI's plain role. EDIT
         * owns the blue role; neither embedded caller leaves its session. */
        const char* reset="\033[0m";
        while(*reset) app_terminal_serial(*reset++);
    }
    else app_terminal_style(0x61);
    return result;
}
const app_file_picker_api app_overlay_api={select_file};
