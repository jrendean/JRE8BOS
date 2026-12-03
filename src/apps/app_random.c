#include "app_random.h"
unsigned int app_random_next(unsigned int* state) {
    unsigned int value=*state&65535U;
    if(!value) value=1;
    value=(value>>1)^((value&1)?0xB400U:0);
    *state=value; return value;
}
