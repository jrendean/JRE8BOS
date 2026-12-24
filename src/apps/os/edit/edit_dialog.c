#include "edit.h"
#include "app_common.h"
#include "app_path.h"
#include "app_file_picker.h"
#include <string.h>
#include "app_overlay.h"

/* Optional EDIT-only auxiliary image. Reuse the bounded directory model;
 * painting calls the active UI's cache-aware renderer, never a second surface.
 * Only this module owns modal focus/page state. No directory iterator survives
 * input, and browsing never changes the shell's working directory. */
static app_picker_model model;
static edit_panel_fn panel;
static unsigned char mode,focus,dirty,help,previous;
enum {FRAME=1,LIST=2,HINT=4,PATH=8};
/* Phased flat work spans; row painting uses 0..80 and 256..335. */
#define text ((char*)(APP_OVERLAY_SCRATCH+128))
#define path ((char*)(APP_OVERLAY_SCRATCH+192))

static unsigned char column(unsigned char i) {return model.entries[i].directory?2:1;}
static unsigned char first(unsigned char pane) {
    unsigned char i;for(i=0;i<model.count;++i) if(column(i)==pane) return i;return 255;
}
static void entry(unsigned char i,unsigned char selected) {
    unsigned char j,y=8,left=column(i)==2?46:12,width=column(i)==2?22:31;
    for(j=0;j<i;++j) if(column(j)==column(i)) ++y;
    strcpy(text,model.entries[i].name);
    panel(y,left,width,text,selected,0);
}
static void page(unsigned char next) {
    if(next) {if(!model.more || model.offset>65535U-APP_PICKER_ROWS) return;model.offset+=APP_PICKER_ROWS;}
    else {if(!model.offset) return;model.offset-=APP_PICKER_ROWS;}
    app_picker_page(&model);model.selected=first(focus);dirty|=LIST;
}
static void move(unsigned char down) {
    unsigned char i=model.selected;
    if(i>=model.count) {model.selected=first(focus);return;}
    if(down) {while(++i<model.count) if(column(i)==focus) {model.selected=i;return;}}
    else {while(i) {--i;if(column(i)==focus) {model.selected=i;return;}}}
    page(down);
}
static int enter(app_editor_state* s,unsigned char accept) {
    unsigned char result=app_picker_enter(&model,path);
    if(result==1) {s->command[0]=s->command_length=0;dirty|=LIST|PATH;model.selected=first(focus);}
    if(result==2) {strcpy(s->command,path);s->command_length=(unsigned char)strlen(path);return accept?'\r':-1;}
    return -1;
}
static int accept_name(app_editor_state* s) {
    if(!s->command_length) return -1;
    if(app_has_wildcard(s->command) && s->command_length<sizeof model.pattern) {
        strcpy(model.pattern,s->command);model.all=0;model.offset=0;app_picker_page(&model);
        s->command[0]=s->command_length=0;dirty|=LIST;return -1;
    }
    if(s->command[0]!='/' && s->command[0]!=92 && s->command[1]!=':') {
        path[0]='/';
        if(!app_path_join(path+1,OS_PATH_MAX-1,model.directory,s->command)) return -1;
        strcpy(s->command,path);s->command_length=(unsigned char)strlen(path);
    }
    return '\r';
}
static void paint(app_editor_state* s,edit_panel_fn draw,edit_cursor_fn cursor) {
    unsigned char y,i,f,d;const char* title;
    panel=draw;
    if(mode!=s->command_mode) {
        mode=s->command_mode;focus=help=0;dirty=FRAME|LIST|HINT|PATH;
        app_picker_start(&model,"","*");
    }
        if(dirty&FRAME) {
            for(y=3;y<=7;y+=2) panel(y,9,62,"",0,0);
            for(y=3;y<=22;++y) panel(y,71,2,"",0,3);
            panel(23,11,62,"",0,3);
            title=mode=='e'?"Open":"Save as";
            memset(text,' ',25);strcpy(text+25,title);panel(2,9,62,text,0,1);
            panel(4,9,62,"File Name:",0,0);
            panel(3,24,42,"",0,1);panel(5,24,42,"",0,2);
            panel(7,12,31,"Files",0,1);panel(7,46,22,"Dirs/Drives",0,1);
            panel(22,9,62,"",0,2);
            panel(21,9,62,"      < OK >          < Cancel >          < Help >",0,0);
        }
        if(dirty&PATH) {strcpy(text,"A:/");strcat(text,model.directory);panel(6,9,62,text,0,0);}
        if(dirty&HINT) panel(20,9,62,help?"Tab fields; arrows choose; Enter accepts; Esc cancels":"",0,4);
        if(dirty&LIST) {
            /* Paint each logical list row once, including empty tail rows.
             * A page/filter change does not rebuild the frame or buttons. */
            for(y=8;y<20;++y) {
                memset(text,' ',58);text[58]=0;
                text[1]=text[31]=text[35]=text[56]=(char)179;f=d=8;
                for(i=0;i<model.count;++i) {
                    if((model.entries[i].directory?d++:f++)==y)
                        memcpy(text+(model.entries[i].directory?37:3),model.entries[i].name,strlen(model.entries[i].name));
                }
                panel(y,9,62,text,0,0);
            }
            previous=255;
        }
        dirty=0;
        i=model.selected<model.count && column(model.selected)==focus?model.selected:255;
        if(previous!=i) {
            if(previous<model.count) entry(previous,0);
            if(i<model.count) entry(i,1);
            previous=i;
        }
        panel(4,24,42,s->command,0,0);
        cursor(26+s->command_length,4);
}
static int key(app_editor_state* s,int value) {
    unsigned char x=(unsigned char)(s->count>>3),y=(unsigned char)(s->operator_count>>4),i,row,pane;
    if(value==APP_EDITOR_CLICK) {
        if(y==21) {
            if(x>=17 && x<=24) return accept_name(s);
            if(x>=33 && x<=45) return 27;
            if(x>=53 && x<=65) {help^=1;dirty|=HINT;}
            return -1;
        }
        if(y==4 && x>=24 && x<66) {focus=0;return -1;}
        pane=x>=46 && x<68?2:x>=12 && x<43?1:0;
        if(!pane || y<8 || y>=20) return -1;
        row=8;
        for(i=0;i<model.count;++i) if(column(i)==pane && row++==y) {
            model.selected=i;focus=pane;return enter(s,0);
        }
        return -1;
    }

    if(value==27 || value==3) return 27;
    if(value=='\t') {focus=(focus+1)%3;if(focus==1 || focus==2) model.selected=first(focus);return -1;}
    if(value==APP_EDITOR_F1) {help^=1;dirty|=HINT;return -1;}
    if(value==APP_EDITOR_SCROLL_UP || value==APP_EDITOR_SCROLL_DOWN) {
        focus=x>=46?2:1;move((unsigned char)(value==APP_EDITOR_SCROLL_DOWN));return -1;
    }
    if(value=='\r' || value=='\n') {


        if(focus==1 || focus==2) return enter(s,1);
        return accept_name(s);
    }
    if(focus==1 || focus==2) {
        if(value==APP_EDITOR_UP || value==APP_EDITOR_DOWN) {move((unsigned char)(value==APP_EDITOR_DOWN));return -1;}
        if(value==APP_EDITOR_LEFT || value==APP_EDITOR_RIGHT) {page((unsigned char)(value==APP_EDITOR_RIGHT));return -1;}
        if(value==8 || value==127) {app_picker_parent(&model);dirty|=LIST|PATH;model.selected=first(focus);return -1;}
    }
    if(value>=32 && value<127) focus=0;
    return value;
}
const edit_dialog_api app_overlay_api={paint,key};
