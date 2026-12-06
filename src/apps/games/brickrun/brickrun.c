#include "model.h"
#include "render.h"
#include "motion.h"
#include "app_common.h"
#include "app_control.h"
#include "app_input.h"
#include "app_frame.h"
#include "app_game_settings.h"
#include "app_psg_effect.h"
br_model br_game; /* Named for native debugger inspection; not a serialized ABI. */
static app_input_state_t input;
static app_game_settings preferences;
static app_psg_effect effect;
static br_mouse_axis mouse;
static br_menu_repeat menu_keys;
static unsigned char last_owner=255;
static unsigned char done,budget,owner,muted,sensitivity=1,extras;
static unsigned char collecting=1;
/* Retained UI state is explicit across frame callbacks and redraws. */
static unsigned char scene=BR_TITLE,previous=BR_TITLE,selection,actions;
static unsigned int pointer_x=160,pointer_y=96,best;
/* Original short game sounds; policy is game-local, sequencer is shared. */
static const app_psg_step sounds[4][2]={
    {{1181,2,14,63,0xC0},{1404,2,10,63,0xC0}},
    {{1772,3,20,63,0xC0},{2362,3,10,63,0xC0}},
    {{590,12,24,0xC0,0xC0},{295,12,12,0xC0,0xC0}},
    {{1772,12,24,63,0x40},{2362,12,24,63,0x80}}
};
static unsigned char checkpoint(void) {
    os_input_event_t event; unsigned char c;
    if(done) return 1;
    /* Short dirty paints run after this frame's input drain. Polling the
     * adapter for every rectangle row costs more than the paint itself.
     * New events remain queued until the next wait; full transitions still
     * service input/check Ctrl-C throughout their longer drawing work. */
    if(collecting && budget) {
        if(!app_input_poll(&event)) {
            if(collecting==2) collecting=0; /* Wait only; long paints keep probing. */
            return done;
        }
        --budget;
        if(app_control_event_is_abort(&event)) { done=1; return 1; }
        app_input_apply(&input,&event);
        if(event.device==INPUT_ADAPTER_DEV_MOUSE && event.type==INPUT_ADAPTER_MSG_MOUSE_MOVE &&
           (event.value_lo || event.value_hi) && (scene!=BR_GAME || event.value_lo)) owner=1;
        if(event.device==1 && event.type==INPUT_ADAPTER_MSG_SNES_STATE && (event.value_lo&(APP_SNES_LEFT|APP_SNES_RIGHT|APP_SNES_UP|APP_SNES_DOWN))) owner=2;
        if(event.device==0 && (event.type==INPUT_ADAPTER_MSG_KEY_CHAR || event.type==INPUT_ADAPTER_MSG_KEY_DOWN || event.type==INPUT_ADAPTER_MSG_KEY_NAV)) {
            c=event.value_lo;
            if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR) {
                if(c=='a'||c=='A'||c=='d'||c=='D'||c=='w'||c=='W'||c=='s'||c=='S') owner=0;
                if(c=='m'||c=='M') extras|=1;
                if(c=='[') extras|=2;
                if(c==']') extras|=4;
            } else if((event.type==INPUT_ADAPTER_MSG_KEY_DOWN && (c==0x1C||c==0x23||c==0x6B||c==0x74||c==0x1D||c==0x1B||c==0x75||c==0x72)) || event.type==INPUT_ADAPTER_MSG_KEY_NAV) owner=0;
        }
    }
    return done;
}
static void sound(unsigned char event) {
    unsigned char id;
    if(muted) return;
    id=(event&(BR_LEVEL|BR_END)) && br_game.mode!=BR_LOST?3:event&BR_LIFE?2:event&BR_HIT?1:0;
    app_psg_effect_start(&effect,0,sounds[id],2);
}
static void show(unsigned char scene,unsigned char selection) {
    unsigned char was_collecting=collecting;collecting=1;budget=64;
    br_menu_clear(&menu_keys);
    if(scene==BR_GAME) { last_owner=255;br_view_board(&br_game,muted); }
    else { br_view_menu(scene,selection,best,muted);br_view_pointer(pointer_x,pointer_y,owner==1); }
    br_view_sensitivity(sensitivity);
    collecting=was_collecting;
}
void transient_main(void) {
    unsigned char old_selection,directions,event,i,failed=0,flags,lost,active_owner,navigation,settings_mask;
    int mouse_dx;
    unsigned int position;
    /* DATA survives a cached COM launch; restore the entry-time input policy. */
    collecting=1;pointer_x=160;pointer_y=96;last_owner=255;
    app_puts("BRICKRUN: original brick breaker; Ctrl-C exits at any time\n");
    app_game_settings_load("BRICKRUN",&preferences,&settings_mask);
    sensitivity=preferences.value[APP_GAME_MOUSE];
    app_input_reset(&input); app_psg_effect_init(&effect); budget=64;
    if(!br_view_begin(checkpoint)) { failed=(unsigned char)!done; goto cleanup; }
    show(scene,selection);
    while(!done) {
        budget=4;collecting=2;
        /* Observe VSYNC between input transactions instead of clearing a
         * deadline crossed while draining reports. Empty reads stop polling. */
        if(done) break;
        i=app_frame_next(4096u,checkpoint);
        /* A frame already pending on entry must not starve the event consumer. */
        if(budget==4) checkpoint();
        collecting=0;
        if(i!=APP_FRAME_OK) { if(i==APP_FRAME_TIMEOUT) failed=1; break; }
        app_psg_effect_tick(&effect,1);
        actions=app_input_actions(&input,1);
        if(input.buttons_pressed&2) actions|=APP_ACTION_PAUSE;
        active_owner=owner;
        directions=active_owner==2?(unsigned char)(((input.snes[0]|input.pressed[0])&APP_SNES_LEFT?APP_ACTION_LEFT:0)|((input.snes[0]|input.pressed[0])&APP_SNES_RIGHT?APP_ACTION_RIGHT:0)):app_input_actions(&input,0);
        mouse_dx=input.mouse_x;lost=input.input_lost;flags=extras;extras=0;
        pointer_x=app_input_move_axis(pointer_x,input.mouse_x,319);
        /* Reverse Y through mirrored coordinates: no negation of INT_MIN. */
        pointer_y=preferences.value[APP_GAME_INVERT_Y]?239-app_input_move_axis(239-pointer_y,input.mouse_y,239):app_input_move_axis(pointer_y,input.mouse_y,239);
        /* Consume before drawing: events captured by renderer checkpoints now
         * remain pending for the next step instead of being cleared/lost. */
        app_input_begin_frame(&input);
        if(flags&2 && sensitivity>1) --sensitivity;
        if(flags&4 && sensitivity<4) ++sensitivity;
        if(flags&6) br_view_sensitivity(sensitivity);
        if(flags&1) { muted=(unsigned char)!muted; app_psg_effect_stop(&effect); br_view_mute(scene,muted); }
        if(lost && scene==BR_GAME) { scene=BR_PAUSE;selection=0;app_psg_effect_stop(&effect);show(scene,selection);continue; }
        if(actions&APP_ACTION_QUIT) {
            if(scene==BR_QUIT) scene=previous;
            else { previous=scene;scene=BR_QUIT; }
            selection=0;app_psg_effect_stop(&effect);show(scene,selection);continue;
        }
        if(scene==BR_GAME) {
            if(actions&APP_ACTION_PAUSE) { scene=BR_PAUSE;selection=0;app_psg_effect_stop(&effect);show(scene,selection);continue; }
            position=(unsigned int)(br_game.paddle-32);
            if(active_owner==1) {
                if(last_owner!=1) br_mouse_align(&mouse,position);
                position=br_mouse_step(&mouse,position,mouse_dx,sensitivity);
            }
            else {
                if((directions&(APP_ACTION_LEFT|APP_ACTION_RIGHT))==APP_ACTION_LEFT) position=app_input_move_axis(position,-(int)preferences.value[active_owner==2?APP_GAME_SNES:APP_GAME_KEYS],256);
                if((directions&(APP_ACTION_LEFT|APP_ACTION_RIGHT))==APP_ACTION_RIGHT) position=app_input_move_axis(position,preferences.value[active_owner==2?APP_GAME_SNES:APP_GAME_KEYS],256);
            }
            last_owner=active_owner;
            br_move(&br_game,(int)position+32);
            event=0;
            if(actions&APP_ACTION_CONFIRM && br_game.mode==BR_SERVE) { br_launch(&br_game);event=BR_BOUNCE; }
            event|=br_tick(&br_game); if(br_game.score>best) best=br_game.score;
            if(event) sound(event);
            if(br_game.mode==BR_LOST || br_game.mode==BR_WON) { scene=br_game.mode==BR_WON?BR_VICTORY:BR_OVER;selection=0;show(scene,selection); }
            else if(event&BR_LEVEL) show(scene,selection);
            else br_view_update(&br_game,muted);
            continue;
        }
        if(scene==BR_HELP) { if(actions&(APP_ACTION_CONFIRM|APP_ACTION_PAUSE)) { scene=BR_TITLE;selection=0;show(scene,selection); } }
        else {
            if(scene==BR_PAUSE && (actions&APP_ACTION_PAUSE)) { scene=BR_GAME;show(scene,selection);continue; }
            old_selection=selection;
            navigation=actions&(APP_ACTION_UP|APP_ACTION_DOWN);
            if(navigation==(APP_ACTION_UP|APP_ACTION_DOWN)) navigation=0;
            navigation=br_menu_step(&menu_keys,navigation);
            if(navigation&APP_ACTION_UP) selection=selection?selection-1:(scene==BR_QUIT?1:2);
            if(navigation&APP_ACTION_DOWN) selection=(selection+1)%(scene==BR_QUIT?2:3);
            if(owner==1 && pointer_x>=80 && pointer_x<280 && pointer_y>=80 && pointer_y<160) {
                i=(unsigned char)((pointer_y-80)/24); if(i<(scene==BR_QUIT?2:3)) selection=i;
            }
            if(actions&APP_ACTION_CONFIRM) {
                if(scene==BR_QUIT) { if(selection) done=1;else scene=previous; }
                else if(selection==2) { previous=scene;scene=BR_QUIT; }
                else if(scene==BR_TITLE && selection==1) scene=BR_HELP;
                else if((scene==BR_OVER||scene==BR_VICTORY) && selection==1) scene=BR_TITLE;
                else if(scene==BR_PAUSE && !selection) scene=BR_GAME;
                else { br_new(&br_game);scene=BR_GAME; }
                selection=0;if(!done) show(scene,selection);
            } else if(selection!=old_selection) br_view_menu_select(old_selection,selection);
        }
        /* Confirm may have entered play above. Sprite zero now belongs to the
         * ball; a menu-pointer update would replace its image until next scene. */
        if(scene!=BR_GAME) br_view_pointer(pointer_x,pointer_y,owner==1);
    }
cleanup:
    app_psg_effect_stop(&effect); br_view_end();
    app_puts(failed?"BRICKRUN: video timeout/setup failed; restored console\n":"BRICKRUN: returned to text console\n");
    app_exit(failed?1:0);
}
