#include "app_random.h"
#include <assert.h>
#include <stdio.h>
static unsigned char seen[8192];
int main(void) {
    unsigned int state=1,i,value,byte; unsigned char mask;
    assert(app_random_next(&state)==0xB400U);
    state=0; assert(app_random_next(&state)==0xB400U);
    state=1;
    for(i=0;i<65535U;++i) {
        value=app_random_next(&state);
        assert(value && (value&65535U)==value);
        byte=value>>3; mask=(unsigned char)(1u<<(value&7));
        assert(!(seen[byte]&mask)); seen[byte]|=mask;
    }
    assert(state==1);
    puts("PASS: shared random generator, zero seed, full 65535-state cycle");
    return 0;
}
