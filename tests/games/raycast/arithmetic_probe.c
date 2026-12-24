#include "../../../src/apps/games/raycast/arithmetic.h"
volatile unsigned char native_finished;
volatile unsigned int native_checksum;
void transient_main(void) {
    unsigned int i;
    for(i=1;i<=2048;++i) native_checksum+=rc_reciprocal(i);
    native_finished=1;for(;;) {}
}
