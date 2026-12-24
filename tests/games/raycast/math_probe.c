#include "../../../src/apps/games/raycast/dda.h"
static unsigned char map[256];
static rc_dda d;
volatile unsigned char native_finished;
volatile unsigned int native_checksum;
void transient_main(void) {
    unsigned int i;
    unsigned char n;
    for(i=0;i<256;++i) map[i]=(i<16 || i>=240 || !(i&15) || (i&15)==15)?1:0;
    map[4*16+9]=2;map[9*16+5]=3;
    for(i=0;i<1024;++i) {
        n=(unsigned char)i;
        d.sx=(unsigned int)n*13;d.sy=(unsigned int)(255-n)*17;
        d.tx=256+(unsigned int)n*7;d.ty=256+(unsigned int)(255-n)*5;
        d.mx=1+(n%14);d.my=1+((n>>4)%14);
        d.stepx=(n&1)?1:-1;d.stepy=(n&2)?1:-1;
        d.distance=256;d.side=0;d.material=1;d.map=map;
        rc_dda_walk(&d);
        native_checksum+=d.distance+d.sx+d.sy+d.mx+d.my+d.side+d.material;
    }
    native_finished=1;for(;;) {}
}
