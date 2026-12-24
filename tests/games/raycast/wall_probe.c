#include "../../../src/apps/games/raycast/wall.h"
static unsigned char pixels[144];
static rc_wall w;
volatile unsigned char native_finished;
volatile unsigned int native_checksum;
void transient_main(void) {
    unsigned int i;
    w.pixels=pixels;w.height=2;
    for(i=0;i<1024;++i) {
        w.color=2+(i&7);w.texture=i&15;
        rc_wall_build(&w);native_checksum+=pixels[i&127];
        if(++w.height>144) w.height=2;
    }
    native_finished=1;for(;;) {}
}
