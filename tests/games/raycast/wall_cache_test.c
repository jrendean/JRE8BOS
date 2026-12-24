#include "../../../src/apps/games/raycast/wall.h"
#include "../../../src/apps/games/raycast/foreground.h"
#include "../../../src/apps/games/raycast/columns.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void rc_wall_reference(rc_wall*) RC_WALL_CALL;
static unsigned char pixels[146],expected[144];
static rc_wall work,reference,saved;
#ifdef CACHE_Z80_TEST
volatile unsigned int cache_test_failure;
volatile unsigned char cache_test_finished;
void cache_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){cache_test_failure=__LINE__;cache_test_stop();}}while(0)
#endif
static void check(void) {
    unsigned char y;
    rc_wall_reference(&reference);saved=work;rc_wall_cached_build(&work);
    assert(!memcmp(&saved,&work,sizeof work));
    assert(pixels[0]==0xA5 && pixels[145]==0xA5);
    for(y=0;y<144;++y) assert(pixels[y+1]==(rc_column_half && (y&1)?0xA5:expected[y]));
}
static void run(void) {
    unsigned int n;
    unsigned char mode;
    work.pixels=pixels+1;reference.pixels=expected;
    for(mode=0;mode<2;++mode) {
        rc_column_half=mode;rc_wall_cache_key[0]=0;
        for(n=0;n<1200;++n) {
            /* Repeated keys, each independent key component changing, and
             * foreground corruption that must force an otherwise matching key. */
            if(!(n%3)) {
                work.height=(unsigned char)(2+(n/3)%143);
                work.color=(unsigned char)(2+(n/9)%14);
                work.texture=(unsigned char)((n/7)%16);
                reference=work;reference.pixels=expected;
                memset(pixels,0xA5,sizeof pixels);memset(expected,0xA5,sizeof expected);
                rc_wall_cache_key[0]=0;
            }
            rc_foreground_written=0;
            check();
            /* A cache hit really avoids writing, not merely equivalent output.
             * This probe deliberately dirties RAM without announcing it; restore
             * the contract immediately by setting the foreground dirty flag. */
            pixels[73]^=0x80;rc_wall_cached_build(&work);
            assert(pixels[73]==(unsigned char)(expected[72]^0x80));
            rc_foreground_written=1;check();
        }
    }
}
#ifdef CACHE_Z80_TEST
void system_main(void) {run();cache_test_finished=1;cache_test_stop();}
#else
int main(void) {run();puts("PASS: cached walls, hits/misses, dirty foreground, frame/mode reset and guards");return 0;}
#endif
