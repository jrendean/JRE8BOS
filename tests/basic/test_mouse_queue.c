#include "basic_mouse_queue.h"
#include <stdio.h>
#define CHECK(c) do { if(!(c)) return __LINE__; } while(0)
int main(void) {
    os_input_event_t e={INPUT_ADAPTER_MSG_MOUSE_MOVE,INPUT_ADAPTER_DEV_MOUSE,127,0},out;
    unsigned int i; long sum=0;
    for(i=0;i<258;++i) CHECK(basic_mouse_push(&e)==1);
    CHECK(basic_mouse_push(&e)==2); /* 32766 + 127 cannot fit. */
    CHECK(!basic_mouse_pop(&out));
    e.value_lo=128;
    for(i=0;i<256;++i) CHECK(basic_mouse_push(&e)==1);
    CHECK(basic_mouse_push(&e)==2); /* -32768 - 128 cannot fit. */
    CHECK(!basic_mouse_pop(&out));
    for(i=0;i<256;++i) CHECK(basic_mouse_push(&e)==1);
    while(basic_mouse_pop(&out)) { CHECK(out.value_lo==128); sum-=128; }
    CHECK(sum==(-32767L-1));
    e.value_lo=1; CHECK(basic_mouse_push(&e)==1);
    e.type=INPUT_ADAPTER_MSG_STATUS; e.device=0;
    e.value_lo=INPUT_ADAPTER_STATUS_INPUT_LOST;
    CHECK(!basic_mouse_push(&e)); CHECK(!basic_mouse_pop(&out));
    puts("PASS: mouse accumulation limits, signed chunks and loss recovery");
    return 0;
}
