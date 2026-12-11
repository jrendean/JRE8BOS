#include "engine.h"
extern void rc_restore_level(const rc_game*);
static const char* const messages[]={
    "ZONE 1/3         ",
    "UNDER ATTACK     ",
    "KEYCARD ACQUIRED ",
    "HEALTH +25       ",
    "NEED BLUE KEYCARD",
    "DOOR UNLOCKED    ",
    "ZONE CLEAR R:NEXT",
    "SUIT LOST R:RETRY",
    "GET BLUE KEYCARD ",
    "E/ENTER / PAD X  ",
    "CLEAR 5 THEN EXIT",
    "FIND GOLD AIRLOCK",
};
static const char* const zones[2]={"ZONE 2/3         ","ZONE 3/3         "};
static const char* message(uint8_t code) {
    volatile uint8_t index=code;if(index>=12) index=0;
    if(!index && rc_stage) return zones[rc_stage-1];
    if(index==6 && rc_stage==2) return "ALL CLEAR R:NEW  ";
    return messages[index];
}
#ifdef RC_PAGE_COLUMN
extern uint8_t rc_column_buffer[144];
#define column rc_column_buffer
#else
static uint8_t column[144];
#endif
/* C callable table in the checked, post-boot $1000..$25FF auxiliary window.
 * Loaded once; the simulation/renderer never replace it or perform SD I/O. */
const rc_engine_api app_overlay_api={RC_ENGINE_REVISION,rc_map,rc_sin,rc_items,
    rc_game_start,rc_game_tick,rc_project,rc_cell,rc_restore_level,message,column};
