#include "../../../src/apps/games/raycast/foreground.h"
#include "../../../src/apps/games/raycast/columns.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void rc_foreground_reference(rc_foreground_work*) RC_FOREGROUND_CALL;
static uint8_t guarded[146],reference[144],order[8]={7,6,5,4,3,2,1,0};
static rc_billboard actors[8],saved[8];
static rc_foreground_work w,r,before;
#ifdef FG_Z80_TEST
volatile unsigned int fg_test_failure;
volatile unsigned char fg_test_finished;
void fg_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){fg_test_failure=__LINE__;fg_test_stop();}}while(0)
#endif
static void run(void) {
    unsigned int n;
    uint8_t i,h,c,mode,y;int16_t center,left,right;
    rc_billboard* p;
    w.pixels=guarded+1;w.actors=actors;w.order=order;
    for(mode=0;mode<2;++mode) for(n=0;n<2400;++n) {
        rc_column_half=mode;
        c=n%80;
        for(i=0;i<8;++i) {
            p=&actors[i];h=4+(n*7+i*31)%109;
            center=(int16_t)c+(int16_t)((n+i*13)%25)-12;
            left=center-h/12-1;right=center+h/12+1;
            p->center=(int8_t)center;p->left=left<0?0:left;p->right=right>79?79:right;
            p->depth=64+i*300;p->height=h;p->kind=(n+i)%3;
            p->top=(n+i*3)%(145-h);p->head=h/4;p->body=h/3;
            p->chest=(uint16_t)h*5/12;p->feet=p->top+(uint16_t)h*3/4;p->ink=i&1?0xEE:0xFF;
        }
        memcpy(saved,actors,sizeof actors);
        w.column=c;w.depth=n&1?65535:64+(n%8)*300;w.count=n%9;w.flash=n&2;
        r=w;r.pixels=reference;before=w;
#ifdef RC_FOREGROUND_COVERAGE
        rc_coverage_build(actors);
#endif
        memset(guarded,0xA5,sizeof guarded);memset(reference,0xA5,sizeof reference);
        rc_foreground_reference(&r);rc_foreground_build(&w);
        assert(guarded[0]==0xA5 && guarded[145]==0xA5);
        for(y=0;y<144;++y) assert(guarded[y+1]==(mode && (y&1)?0xA5:reference[y]));
#ifdef RC_WALL_CACHE
        /* A clean result must prove all RAM bytes survived composition.
         * False dirty results cost work; false clean results corrupt reuse. */
        if(!rc_foreground_written) for(y=0;y<144;++y) assert(guarded[y+1]==0xA5);
        if(!w.count && (c<35 || c>44)) assert(!rc_foreground_written);
#endif
        assert(!memcmp(actors,saved,sizeof actors) && !memcmp(&w,&before,sizeof w));
        for(i=0;i<8;++i) assert(order[i]==7-i);
    }
}
#ifdef FG_Z80_TEST
void system_main(void) {run();fg_test_finished=1;fg_test_stop();}
#else
int main(void) {run();puts("PASS: 2400 foreground columns, frozen raster, occlusion, clipping, sources and guards");return 0;}
#endif
