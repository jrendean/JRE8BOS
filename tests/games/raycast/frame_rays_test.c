#include "../../../src/apps/games/raycast/model.h"
#include "../../../src/apps/games/raycast/rays.h"
#include <assert.h>
#include <stdio.h>
static rc_player player;
static rc_hit hit,reference;
#ifndef FRAME_PART
#define FRAME_PART 0
#endif
void rc_ray_reference(const rc_player*,uint8_t,rc_hit*);
#ifdef FRAME_Z80_TEST
volatile unsigned int frame_test_failure;
volatile unsigned char frame_test_finished;
void frame_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){frame_test_failure=__LINE__;frame_test_stop();}}while(0)
#endif
static void compare(void) {
    assert(hit.distance==reference.distance && hit.material==reference.material);
    assert(hit.side==reference.side && hit.texture==reference.texture);
}
static void run(void) {
    uint8_t angle,col,pass,room;
    for(angle=0;angle<128;++angle) if((angle&1)==FRAME_PART) for(room=0;room<3;++room) {
        rc_new(&player);player.angle=angle;
#if defined(_Z80) || defined(RC_NATIVE_FRAME_6502)
        rc_ray_begin(&player);
#endif
        for(pass=0;pass<2;++pass) for(col=0;col<80;++col) {
            uint8_t ray=79-col;
            /* Change fractions and live door content within one angle batch.
             * Revisit in warm order, then change angle in the next begin. */
            player.x=(int16_t)((room?room+3:7)*256+64+(col&15));
            player.y=(int16_t)((room?room+4:12)*256+96-((col*3)&15));
            rc_map[RC_DOOR_INDEX]=(col&1)?0:5;
            rc_ray_reference(&player,ray,&reference);
#if defined(_Z80) || defined(RC_NATIVE_FRAME_6502)
            rc_ray_ready(&player,ray,&hit);compare();assert(!rc_ray_cached);
#else
            rc_ray(&player,ray,&hit);compare();
#endif
        }
        /* The ordinary API still updates angle selection itself. */
        player.angle=(uint8_t)((angle+17)&127);
        rc_ray(&player,39,&hit);rc_ray_reference(&player,39,&reference);compare();
    }
}
#ifdef FRAME_Z80_TEST
void system_main(void) {run();frame_test_finished=1;frame_test_stop();}
#else
int main(void) {run();puts("PASS: all-angle frame batches, live fractions/map, warm cache and ordinary API");return 0;}
#endif
