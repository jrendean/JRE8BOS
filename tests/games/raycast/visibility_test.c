#include "../../../src/apps/games/raycast/model.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
uint8_t rc_visible_reference(const rc_player*,int16_t,int16_t);
static rc_player player;
#ifdef VISIBILITY_Z80_TEST
volatile unsigned int visibility_test_failure;
volatile unsigned char visibility_test_finished;
void visibility_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){visibility_test_failure=__LINE__;visibility_test_stop();}}while(0)
#endif
static void run(void) {
    static const int16_t edges[]={-257,-256,-1,0,1,255,256,4095,4096,4351,8191};
    static const uint8_t fractions[]={0,1,128,255};
    unsigned int from,to;
    uint8_t state,i,j;
    int16_t x,y;
    for(state=0;state<2;++state) {
        rc_new(&player);if(state) memset(rc_map,0,sizeof rc_map);
        for(from=0;from<256;++from) for(to=0;to<256;to+=7) {
            player.x=(int16_t)((from&15)*256+fractions[from&3]);
            player.y=(int16_t)((from>>4)*256+fractions[(from>>2)&3]);
            x=(int16_t)((to&15)*256+fractions[(to>>2)&3]);
            y=(int16_t)((to>>4)*256+fractions[to&3]);
            rc_map[RC_DOOR_INDEX]=(to&1)?0:5;
            assert(rc_visible(&player,x,y)==rc_visible_reference(&player,x,y));
        }
        for(i=0;i<sizeof edges/sizeof edges[0];++i) for(j=0;j<sizeof edges/sizeof edges[0];++j) {
            player.x=edges[i];player.y=edges[j];
            for(to=0;to<sizeof edges/sizeof edges[0];++to) {
                x=edges[to];y=edges[(to+3)%(sizeof edges/sizeof edges[0])];
                assert(rc_visible(&player,x,y)==rc_visible_reference(&player,x,y));
            }
        }
    }
}
#ifdef VISIBILITY_Z80_TEST
void system_main(void) {run();visibility_test_finished=1;visibility_test_stop();}
#else
int main(void) {run();puts("PASS: byte-cell LOS, full-width oracle, all origins, fractions, live doors and exits");return 0;}
#endif
