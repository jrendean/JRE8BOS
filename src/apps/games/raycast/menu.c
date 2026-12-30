#include "engine.h"
#include "control.h"

static unsigned char selection;

static void highlight(unsigned char row,unsigned char selected,rc_draw_text text) {
    static const char* const items[]={"START GAME","HELP      ","QUIT      "};
    unsigned char y=13+row*3;
    text(12,y,selected?">":" ",11);
    text(15,y,items[row],selected?15:6);
}

/* Consume command edges, never held directions. Repaint only the changed rows. */
static unsigned char choose(const app_input_state_t* input,rc_draw_text text) {
    unsigned char next=selection;
    if((input->commands&APP_ACTION_UP) || (input->pressed[0]&APP_SNES_UP))
        next=selection?selection-1:2;
    if((input->commands&APP_ACTION_DOWN) || (input->pressed[0]&APP_SNES_DOWN))
        next=selection==2?0:selection+1;
    if(next!=selection) {
        highlight(selection,0,text);
        selection=next;
        highlight(next,1,text);
    }
    if((input->commands&APP_ACTION_CONFIRM) || (input->pressed[0]&(APP_SNES_A|APP_SNES_B)))
        return selection==0?RC_RESTART:selection==1?RC_TOGGLE_HELP:RC_MENU_QUIT;
    return 0;
}

static void draw(unsigned char scene,unsigned char muted,rc_draw_text text) {
    text(2,1,"BOS BREACH",15);text(22,1,muted?"M SOUND: OFF":"M SOUND: ON ",7);
    /* The resident game fills columns 8, 19 and 25 after each scene load. */
    text(1,2,"[] SPD: /3 K TURN: /3 V:    RAYS",6);
    if(scene==RC_PLAY_SCENE) {
        text(2,24,"HEALTH     /100  KILLS     /5",7);
        text(2,25,"KEYCARD --          H/Y HELP",6);
        text(2,23,"----------------------------",5);
        text(2,28,"----------------------------",5);
    } else if(scene==RC_TITLE) {
        text(5,5,"[]==========================[]",9);
        text(13,7,"R A Y C A S T",15);
        text(10,9,"SECTOR 7 / LOCKDOWN",14);
        text(5,11,"[]==========================[]",9);
        selection=0;
        highlight(0,1,text);
        highlight(1,0,text);
        highlight(2,0,text);
        text(6,23,"THREE ZONES   /   ONE WAY OUT",11);
        text(5,26,"UP/DOWN  MOVE     A/B  SELECT",7);
        text(5,28,"W/S      MOVE   ENTER  SELECT",6);
    } else {
        text(14,6,"FIELD MANUAL",14);
        text(3,8,"TAKE THE BLUE KEYCARD. OPEN THE",7);
        text(3,9,"DOOR. CLEAR ALL FIVE SENTINELS.",7);
        text(3,10,"REACH THE GOLD AIRLOCK IN THE SE.",7);
        text(3,11,"GREEN CROSSES RESTORE 25 HEALTH.",12);
        text(3,13,"ACTION          KEYS       PAD",14);
        text(3,14,"WALK / TURN     W S / A D  D-PAD",15);
        text(3,15,"STRAFE          Z X        L R",15);
        text(3,16,"FIRE            SPACE      A B",15);
        text(3,17,"OPEN DOOR       E ENTER    X",15);
        text(3,18,"NEXT/RETRY/NEW  R          X",15);
        text(3,19,"PAUSE           P          START",15);
        text(3,20,"QUIT            Q          SELECT",15);
        text(3,22,"[ ] WALK SPEED  K TURN RATE",6);
        text(3,23,"V 80/40/40R/40T  M SOUND  T AUTO",6);
        text(3,25,"[^] [>] [V] [<]  HIT DIRECTION",10);
        text(3,28,"H / PAD Y OR ENTER / A B  RETURN",14);
    }
}
const rc_menu_api app_overlay_api={RC_ENGINE_REVISION,draw,choose};