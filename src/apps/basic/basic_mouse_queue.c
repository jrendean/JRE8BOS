#include "basic_mouse_queue.h"
static int pending[3];
void basic_mouse_reset(void) { pending[0]=pending[1]=pending[2]=0; }
static unsigned char add(unsigned char axis,unsigned char byte) {
    int delta=byte&128?(int)byte-256:byte;
    if((delta>0 && pending[axis]>32767-delta) ||
       (delta<0 && pending[axis]<(-32767-1)-delta)) {
        basic_mouse_reset(); return 0;
    }
    pending[axis]+=delta; return 1;
}
unsigned char basic_mouse_push(const os_input_event_t* e) {
    if(e->type==INPUT_ADAPTER_MSG_STATUS && e->device==0 &&
       e->value_lo==INPUT_ADAPTER_STATUS_INPUT_LOST && !e->value_hi) basic_mouse_reset();
    if(e->device!=INPUT_ADAPTER_DEV_MOUSE) return 0;
    if(e->type==INPUT_ADAPTER_MSG_MOUSE_MOVE) {
        if(!add(0,e->value_lo) || !add(1,e->value_hi)) return 2;
        return 1;
    }
    if(e->type==INPUT_ADAPTER_MSG_MOUSE_WHEEL && !e->value_hi)
        return add(2,e->value_lo)?1:2;
    return 0;
}
static unsigned char take(unsigned char axis) {
    int n=pending[axis];
    if(n>127) n=127; else if(n< -128) n= -128;
    pending[axis]-=n; return (unsigned char)n;
}
unsigned char basic_mouse_pop(os_input_event_t* e) {
    e->device=INPUT_ADAPTER_DEV_MOUSE;
    if(pending[0] || pending[1]) {
        e->type=INPUT_ADAPTER_MSG_MOUSE_MOVE;
        e->value_lo=take(0); e->value_hi=take(1); return 1;
    }
    if(pending[2]) {
        e->type=INPUT_ADAPTER_MSG_MOUSE_WHEEL;
        e->value_lo=take(2); e->value_hi=0; return 1;
    }
    return 0;
}
