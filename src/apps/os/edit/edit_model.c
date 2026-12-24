#include "edit.h"
#include <string.h>
/* The UI translates shortcuts/menu selections into shared transactions and
 * file commands. It owns neither a second filesystem nor a text-buffer copy. */
enum {OPEN=0,SAVE,SAVE_AS,CLOSE,QUIT,UNDO,COPY,CUT,PASTE,FIND,NEXT,BUFFER,LIST,HELP};
static const unsigned char first[]={OPEN,UNDO,FIND,BUFFER,HELP};
static const unsigned char sizes[]={5,4,2,2,1};
static const unsigned char anchors[]={0,8,16,26,37};
static const unsigned char shortcuts[]={15,19,17,26,3,24,22,6,7,2};
static const unsigned char shortcut_actions[]={OPEN,SAVE,QUIT,UNDO,COPY,CUT,PASTE,FIND,NEXT,BUFFER};
static const char* const labels[]={"Open ^O","Save ^S","Save as","Close","Quit ^Q",
    "Undo ^Z","Copy ^C","Cut ^X","Paste ^V",
    "Find ^F","Next F3/^G","Next ^B","List",
    "Keys"};
static void point(app_editor_state* s,unsigned char drag) {
    s->action=APP_EDITOR_POINT;s->action_flag=drag;s->register_pending|=2;
}
static unsigned char command(app_editor_state* s,const char* text) {
    strcpy(s->command,text);s->command_mode=':';s->action=APP_EDITOR_COMMAND;return APP_EDITOR_EDIT;
}
static void prompt(app_editor_state* s,unsigned char mode) {
    s->command_mode=mode;s->command_length=0;s->command[0]=0;
}
static unsigned char action(app_editor_state* s,unsigned char which) {
    unsigned int at,end,length=app_text_length(&s->text);
    s->group=0;
    switch(which) {
    case OPEN: prompt(s,'e');break;
    case SAVE: if(s->path[0]) return command(s,"w"); /* Untitled needs a name. */
    case SAVE_AS: prompt(s,'w');break;
    case CLOSE: if(!s->dirty) return command(s,"bd");prompt(s,'D');break;
    case QUIT:
        if(!s->dirty && (s->other.object==255 || !s->other.dirty)) return APP_EDITOR_QUIT;
        prompt(s,'Q');break;
    case UNDO: app_editor_undo_change(s);break;
    case COPY: case CUT:
        if(s->marked) {at=s->cursor;end=s->mark;if(at>end){length=at;at=end;end=length;}}
        else {at=app_editor_line_start(s,s->cursor);end=app_editor_line_end(s,s->cursor);if(end<length) ++end;}
        if(which==COPY) app_editor_copy(s,at,end-at,0,(unsigned char)!s->marked);
        else app_editor_delete(s,at,end-at,0,(unsigned char)!s->marked);
        s->marked=0;s->repaint=1;
        break;
    case PASTE: app_editor_paste(s,0,s->marked?2:1,1);break;
    case FIND: prompt(s,'/');break;
    case NEXT: app_editor_find(s,"",s->search_back);break;
    case BUFFER: return command(s,"bn");
    case LIST: return command(s,"buffers");
    case HELP: strcpy(s->message,"^U/E: start/end");break;
    }
    return APP_EDITOR_EDIT;
}
void edit_paint(app_editor_state* s) {
    static unsigned char bar_visible;unsigned char i,left;const char* text;
    if(!bar_visible) {app_editor_screen_row(0,"File    Edit    Search    Buffers    Help");bar_visible=1;}
    if(s->command_mode) {
        app_editor_screen_panel(7,14,50,app_editor_prompt_label(s->command_mode),0,1);
        text=(s->command_mode=='Q' || s->command_mode=='D')?"[ Yes ]       [ No ]":"[ OK ]        [ Cancel ]";
        app_editor_screen_panel(8,14,50,text,0,0);
        app_editor_screen_panel(9,14,50,s->command,1,0);
        app_editor_screen_panel(10,14,50,"",0,2);
        app_editor_screen_cursor(16+s->command_length,9);goto pointer;
    }
    if(!s->menu) goto pointer;
    left=anchors[s->menu-1];
    app_editor_screen_panel(1,left,28,"",0,1);
    for(i=0;i<sizes[s->menu-1];++i) {
        app_editor_screen_panel(i+2,left,28,labels[first[s->menu-1]+i],(unsigned char)(i==s->menu_item),0);
    }
    app_editor_screen_panel(i+2,left,28,"",0,2);
    app_editor_screen_cursor(left+2,s->menu_item+2);
pointer:
    if(s->register_pending&128) app_editor_screen_cursor((unsigned char)(s->count>>3),(unsigned char)(s->operator_count>>4));
}
unsigned char edit_key(app_editor_state* s,int key) {
    unsigned int length=app_text_length(&s->text);unsigned char mode=s->command_mode,which;
    s->message[0]=0;
    if(key==APP_EDITOR_DRAG) {
        which=(unsigned char)(s->operator_count>>4);
        if(!mode && !s->menu && which && which<=21) point(s,1);
        return APP_EDITOR_EDIT;
    }
    if(key==APP_EDITOR_CLICK) {
        if(mode) {
            which=(unsigned char)(s->count>>3);
            if((s->operator_count>>4)!=8) return APP_EDITOR_EDIT;
            if(which>=16 && which<=22) key=(mode=='Q' || mode=='D')?'y':'\r';
            else if(which>=30 && which<=39) key=27;
            else return APP_EDITOR_EDIT;
        } else {
        mode=(unsigned char)(s->operator_count>>4);which=(unsigned char)(s->count>>3);
        if(!mode) {
            if(which>40) {s->menu=0;s->repaint=1;return APP_EDITOR_EDIT;}
            which=4;while(which && (s->count>>3)<anchors[which]) --which;
            s->menu=s->menu==which+1?0:which+1;s->menu_item=0;s->repaint=1;
        } else if(s->menu) {
            s->repaint=1;
            if(mode>=2 && mode<2+sizes[s->menu-1] && which>=anchors[s->menu-1] && which<anchors[s->menu-1]+28) {
                which=first[s->menu-1]+mode-2;s->menu=0;return action(s,which);
            }
            s->menu=0;
        } else if(mode<=21) point(s,0);
        return APP_EDITOR_EDIT;
        }
    }
    s->register_pending&=1; /* Keyboard activity restores the editing caret. */
    if(mode) {
        if(key==27 || key==3) {s->command_mode=0;s->repaint=1;return APP_EDITOR_EDIT;}
        if(mode=='Q' || mode=='D') {
            s->command_mode=0;s->repaint=1;
            if(key=='y' || key=='Y') {if(mode=='Q') return APP_EDITOR_QUIT;return command(s,"bd!");}
            return APP_EDITOR_EDIT;
        }
        if(mode=='e' && key=='\t') {s->command_mode=0;return command(s,"browse");}
        if(key=='\r' || key=='\n') {
            s->command_mode=0;s->repaint=1;
            if(mode=='/') app_editor_find(s,s->command,0);
            else if(s->command_length) {
                which=s->command_length+1;do {s->command[which+1]=s->command[which-1];}while(--which);s->command[0]=(char)mode;s->command[1]=' ';
                s->command_mode=':';s->action=APP_EDITOR_COMMAND;
            }
        } else if(key==8 || key==127) {if(s->command_length) s->command[--s->command_length]=0;}
        else if(key>=32 && key<127 && s->command_length<OS_PATH_MAX-1) {
            s->command[s->command_length++]=(char)key;s->command[s->command_length]=0;
        }
        return APP_EDITOR_EDIT;
    }
    if(key==APP_EDITOR_F10 || key==28) {s->menu=s->menu?0:1;s->menu_item=0;s->group=0;s->repaint=1;return APP_EDITOR_EDIT;}
    if(s->menu) {
        if(key==27 || key==3) {s->menu=0;s->repaint=1;}
        else if(key==APP_EDITOR_LEFT || key==APP_EDITOR_RIGHT) {
            s->menu=(unsigned char)(key==APP_EDITOR_RIGHT?s->menu%5+1:(s->menu+3)%5+1);s->menu_item=0;s->repaint=1;
        } else if(key==APP_EDITOR_UP || key==APP_EDITOR_DOWN) {
            s->menu_item=(unsigned char)((s->menu_item+(key==APP_EDITOR_DOWN?1:sizes[s->menu-1]-1))%sizes[s->menu-1]);
        } else if(key=='\r' || key=='\n') {
            which=first[s->menu-1]+s->menu_item;s->menu=0;s->repaint=1;return action(s,which);
        }
        return APP_EDITOR_EDIT;
    }
    if(s->marked && key!=3 && key!=24 && key!=22) {s->repaint=1;s->marked=0;}
    if(key==APP_EDITOR_F3) key=7;
    if(key==APP_EDITOR_F6) key=2;
    for(which=0;which<sizeof shortcuts;++which) if(key==shortcuts[which]) return action(s,shortcut_actions[which]);
    switch(key) {
    case 12: return command(s,"browse");
    case APP_EDITOR_F1: return action(s,HELP);
    case APP_EDITOR_LEFT: if(s->cursor) --s->cursor;s->group=0;break;
    case APP_EDITOR_RIGHT: if(s->cursor<length) ++s->cursor;s->group=0;break;
    case APP_EDITOR_UP: case APP_EDITOR_DOWN: app_editor_vertical(s,(unsigned char)(key==APP_EDITOR_DOWN));s->group=0;break;
    case 21: s->cursor=app_editor_line_start(s,s->cursor);s->group=0;break;
    case 5: s->cursor=app_editor_line_end(s,s->cursor);s->group=0;break;
    case 8: case 127: app_editor_backspace(s);break;
    case '\r': case '\n': app_editor_insert(s,'\n');break;
    default: if(key=='\t' || (key>=32 && key<127)) app_editor_insert(s,(unsigned char)key);break;
    }
    return APP_EDITOR_EDIT;
}
