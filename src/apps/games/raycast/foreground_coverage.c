#include "foreground.h"
#include <string.h>
/* Private native-painter acceleration. Bits identify actors, independent of
 * far-to-near order and live wall depth. Rebuilt after every projection pass;
 * no coverage from a previous camera pose or removed actor may survive. */
uint8_t rc_actor_columns[80];
#if !defined(_Z80) || !defined(RC_COVERAGE_NATIVE)
void rc_coverage_build(const rc_billboard* actors) {
    uint8_t i,col,last,mask=1;
    memset(rc_actor_columns,0,sizeof rc_actor_columns);
    for(i=0;i<8;++i) {
        if(actors[i].height) {
            last=actors[i].right;if(last>79) last=79;
            for(col=actors[i].left;col<=last;++col) rc_actor_columns[col]|=mask;
        }
        mask<<=1;
    }
}
#endif
