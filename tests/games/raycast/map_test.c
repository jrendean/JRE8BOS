#include "../../../src/apps/games/raycast/model.h"
#include <assert.h>
#include <stdio.h>
/* Frozen revision-3 layout extracted from the preceding tested Z80 engine
 * EA3E54DB0DB028FAAE004C89EED8F2698F6CFD104CD61AB2CF327952495B7CA4.
 * Keep independent of the packed production initializer. */
static const uint8_t expected[256]={
 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,2,2,0,0,0,0,0,0,3,3,0,0,0,1,
 1,0,2,0,0,0,0,0,0,0,0,3,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,0,0,2,2,0,0,0,0,3,0,0,0,0,1,
 1,0,0,0,2,0,0,0,0,0,3,0,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,1,1,1,1,1,1,5,1,1,1,1,1,1,1,1,
 1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,
 1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,2,2,0,0,3,3,0,0,2,2,0,0,4,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
};
static rc_player player;
static rc_game game;
void rc_restore_level(const rc_game*);
#ifdef MAP_Z80_TEST
volatile unsigned int map_test_failure;
volatile unsigned char map_test_finished;
void map_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){map_test_failure=__LINE__;map_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int i;
    rc_new(&player);
    for(i=0;i<256;++i) assert(rc_map[i]==expected[i]);
    game.door_open=1;rc_restore_level(&game);
    for(i=0;i<256;++i) assert(rc_map[i]==(i==RC_DOOR_INDEX?0:expected[i]));
    rc_new(&player);
    for(i=0;i<256;++i) assert(rc_map[i]==expected[i]);
}
#ifdef MAP_Z80_TEST
void system_main(void) {run();map_test_finished=1;map_test_stop();}
#else
int main(void) {run();puts("PASS: packed map matches frozen prior layout, open door and reset");return 0;}
#endif