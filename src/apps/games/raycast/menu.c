#include "engine.h"
static void draw(unsigned char scene,unsigned char muted,rc_draw_text text) {
    text(2,1,"BOS BREACH",15);text(22,1,muted?"M SOUND: OFF":"M SOUND: ON ",7);
    text(2,2,"SPEED  /3 K TURN  /3 V:    RAYS",6);
    if(scene==1) {
        text(2,24,"HEALTH     /100   KILLS    /5",7);
        text(2,25,"KEYCARD -- E/ENTER PAD X USE",6);
        text(2,26,"W/S WALK A/D TURN Q QUIT",6);
        text(2,27,"SPACE FIRE Z/X STRAFE H HELP",6);
        text(2,29,"V:80/40/40R K:TURN []:WALK",6);
    } else {
        text(8,6,scene==0?"SECTOR 7 / LOCKDOWN":"FIELD MANUAL",14);
        text(3,8,"THREE ZONES - R ADVANCES WHEN CLEAR",7);
        text(3,10,"RECOVER THE BLUE KEYCARD",15);
        text(3,12,"E / ENTER / PAD X: UNLOCK DOOR",15);
        text(3,14,"CLEAR FIVE HOSTILE SENTINELS",15);
        text(3,16,"RETURN TO THE GOLD SE AIRLOCK",15);
        text(3,18,"GREEN CROSSES RESTORE 25 HEALTH",12);
        text(3,21,scene==0?"SPACE / ENTER / A: BEGIN":"SPACE / ENTER / A: RETURN",14);
        text(3,23,"W/S WALK  A/D TURN  Z/X STRAFE",6);
        text(3,25,"SPACE FIRE K TURN 1-3 [^>] HIT",6);
        text(3,27,"P PAUSE R RETRY/NEXT H HELP Q QUIT",6);
        text(3,29,"T:AUTO []:SPEED V:80/40/40R",6);
    }
}
typedef struct {unsigned int revision;void (*draw)(unsigned char,unsigned char,rc_draw_text);} menu_api;
const menu_api app_overlay_api={RC_ENGINE_REVISION,draw};
