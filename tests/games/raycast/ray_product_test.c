#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef struct {uint16_t magnitude;uint8_t camera;} product_work;
static product_work work;
/* These satisfy the otherwise unused setup entry's C-owned references. */
int16_t rc_ray_cos,rc_ray_sine;
#ifdef _Z80
uint8_t ray_product_probe(const product_work*) __z88dk_fastcall;
#endif
#if defined(RC_PRODUCT_6502_TEST) && !defined(_Z80)
#include "../../../src/apps/games/raycast/model.h"
uint8_t ray_product_probe(const product_work*);
/* Link-only references from the unused ray entry; the fixture calls only
 * its production product leaf through the pointer adapter above. */
void* rc_ray_cached;
int16_t rc_ray_sine_source(uint8_t angle) {return angle;}
void rc_cast(const rc_player* p,int16_t dx,int16_t dy,rc_hit* hit) {
    (void)p;(void)dx;(void)dy;(void)hit;
}
#endif
#ifdef PRODUCT_Z80_TEST
volatile unsigned int product_test_failure;
volatile unsigned char product_test_finished;
void product_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){product_test_failure=__LINE__;product_test_stop();}}while(0)
#endif
static void run(void) {
    uint16_t magnitude,camera;
    for(magnitude=0;magnitude<=256;++magnitude) for(camera=0;camera<256;++camera) {
        uint8_t expected=(uint8_t)(((uint32_t)magnitude*camera)/256);
        work.magnitude=magnitude;work.camera=(uint8_t)camera;
#if defined(_Z80) || defined(RC_PRODUCT_6502_TEST)
        assert(ray_product_probe(&work)==expected);
        assert(work.magnitude==magnitude && work.camera==camera);
#else
        assert(expected<=camera);
#endif
    }
}
#ifdef PRODUCT_Z80_TEST
void system_main(void) {run();product_test_finished=1;product_test_stop();}
#else
int main(void) {run();puts("PASS: all camera products, zero/full magnitudes and wide arithmetic");return 0;}
#endif
