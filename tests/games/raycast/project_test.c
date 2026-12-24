#include "../../../src/apps/games/raycast/model.h"
#include <assert.h>
#include <stdio.h>
static rc_player p;
static int16_t depth,side;
static const int16_t delta[]={-4095,-3073,-1025,-257,-256,-255,-1,0,1,255,256,257,1025,3073,4095};
#ifdef PROJECT_Z80_TEST
volatile unsigned int project_test_failure;
volatile unsigned char project_test_finished;
void project_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){project_test_failure=__LINE__;project_test_stop();}}while(0)
#endif
static int16_t q8(int32_t value) {return (int16_t)(value/256L);}
static void run(void) {
    uint8_t a,i,j;int16_t dx,dy,c,s;
    p.x=123;p.y=234;
    for(a=0;a<128;++a) {
        p.angle=a;c=rc_sin(a+32);s=rc_sin(a);
        for(i=0;i<15;++i) for(j=0;j<15;++j) {
            dx=delta[i];dy=delta[j];
            rc_project(&p,p.x+dx,p.y+dy,&depth,&side);
            assert(depth==q8((int32_t)dx*c+(int32_t)dy*s));
            assert(side==q8((int32_t)dy*c-(int32_t)dx*s));
        }
    }
}
#ifdef PROJECT_Z80_TEST
void system_main(void) {run();project_test_finished=1;project_test_stop();}
#else
int main(void) {run();puts("PASS: 28800 projections, all angles, signed fractions/cancellation and map-delta boundaries");return 0;}
#endif
