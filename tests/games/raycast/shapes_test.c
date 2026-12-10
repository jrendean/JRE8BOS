#include <stdint.h>
#include <assert.h>
#include <stdio.h>
extern const uint8_t rc_actor_body[113];
#ifdef RC_ACTOR_PACK
extern const uint8_t rc_actor_delta[15];
#else
extern const uint8_t rc_actor_chest[113];
#endif
#ifdef SHAPES_Z80_TEST
volatile unsigned int shapes_test_failure;
volatile unsigned char shapes_test_finished;
void shapes_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){shapes_test_failure=__LINE__;shapes_test_stop();}}while(0)
#endif
static void run(void) {
    uint16_t h;
    for(h=0;h<=112;++h) {
        assert(rc_actor_body[h]==h/3);
        assert((rc_actor_body[h]>>2)==h/12);
#ifdef RC_ACTOR_PACK
        assert(rc_actor_body[h]+(rc_actor_body[h]>>2)+((rc_actor_delta[h>>3]>>(h&7))&1)==(uint32_t)h*5/12);
#else
        assert(rc_actor_chest[h]==(uint32_t)h*5/12);
#endif
    }
}
#ifdef SHAPES_Z80_TEST
void system_main(void) {run();shapes_test_finished=1;shapes_test_stop();}
#else
int main(void) {run();puts("PASS: every actor shape height and independent body/radius/chest arithmetic");return 0;}
#endif
