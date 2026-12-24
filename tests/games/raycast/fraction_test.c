#include "../../../src/apps/games/raycast/rays.h"
#include <assert.h>
#include <stdio.h>
#ifdef FRACTION_Z80_TEST
volatile unsigned int fraction_test_failure;
volatile unsigned char fraction_test_finished;
void fraction_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){fraction_test_failure=__LINE__;fraction_test_stop();}}while(0)
#endif
#ifdef _Z80
/* Link-only stubs for the unused cast entry in the production math object.
 * This fixture calls only its fraction/product leaves, via the test adapter. */
rc_ray_entry* rc_ray_cached;
const uint8_t* rc_cast_map_source(void) {return 0;}
uint16_t rc_reciprocal(uint16_t value) {return value;}
#include "fraction_cases.h"
#endif
static void run(void) {
#ifdef _Z80
    fraction_cases();
#endif
}
#ifdef FRACTION_Z80_TEST
void system_main(void) {run();fraction_test_finished=1;fraction_test_stop();}
#else
int main(void) {run();puts("PASS: fraction fixture portable adapter");return 0;}
#endif
