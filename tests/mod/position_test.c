#include "app_resource.h"
#include <assert.h>
#include <stdio.h>
static const unsigned long positions[]={0,1,65533UL,65534UL,65535UL,65536UL,
    131068UL,131069UL,131070UL,131071UL,131072UL,196603UL,196604UL,196605UL,
    196606UL,196608UL,262138UL,262139UL,262140UL};
#ifdef MOD_POSITION_Z80_TEST
volatile unsigned int mod_position_test_failure;
volatile unsigned char mod_position_test_finished;
void mod_position_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){mod_position_test_failure=__LINE__;mod_position_test_stop();}} while(0)
#endif
static void run(void) {
    unsigned char i,segment;unsigned int offset;
    for(i=0;i<sizeof positions/sizeof positions[0];++i) {
        segment=app_resource_segment(positions[i],&offset);
        assert(segment==positions[i]/65535UL && offset==positions[i]%65535UL);
    }
}
#ifdef MOD_POSITION_Z80_TEST
void system_main(void){run();mod_position_test_finished=1;mod_position_test_stop();}
#else
int main(void){run();puts("PASS: segmented resource positions around every 64K boundary");return 0;}
#endif
