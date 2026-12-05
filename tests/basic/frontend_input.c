/* Production frontend, independent adapter/bank fakes. Device state uses the
 * shared SDK reducer so marker ordering is checked at its actual consumer. */
#ifndef _Z80
#define _6502
#endif
#include "basic/basic_runtime.h"
#include "app_overlay.h"
#include <stdio.h>
#include <string.h>
static os_vector_table_t services;
#undef os
#define os (&services)
#define IMAGE_TUPLE(name) BASIC_##name##_BYTES=128, BASIC_##name##_ENTRY=0x4200, \
    BASIC_##name##_BSS=0x4300, BASIC_##name##_BSS_BYTES=1
enum { IMAGE_TUPLE(ENGINE), IMAGE_TUPLE(CONTROL), IMAGE_TUPLE(DEVICE),
       IMAGE_TUPLE(STR), IMAGE_TUPLE(MEM), IMAGE_TUPLE(FIL),
       BASIC_IO_BYTES_IMAGE=128,BASIC_IO_ENTRY=0x4200,BASIC_IO_BSS=0x4300,BASIC_IO_BSS_BYTES=1 };
#include "../../src/apps/basic/basic_app.c"

volatile unsigned int frontend_input_failure;
volatile unsigned char frontend_input_finished;
static os_input_event_t incoming[4];
static unsigned char incoming_at,incoming_count,read_fault,write_fault;
#ifdef _6502
static unsigned char retained[BASIC_INPUT_BYTES];
#endif
static app_input_state_t observed;
#define CHECK(c) do { if(!(c)) { frontend_input_failure=__LINE__; return; } } while(0)
static unsigned char poll_input(os_input_event_t* out) {
    if(incoming_at==incoming_count) return 0;
    *out=incoming[incoming_at++]; return 1;
}
static unsigned char read_object(unsigned char id,unsigned int at,unsigned char* out,
    unsigned int n,unsigned int* done) {
    (void)id; *done=0;
#ifdef _6502
    if(read_fault) { read_fault=0; return MEMORY_BANK_BAD_RANGE; }
    if(at<BASIC_INPUT_OFFSET || at-BASIC_INPUT_OFFSET>BASIC_INPUT_BYTES-n) return MEMORY_BANK_BAD_RANGE;
    memcpy(out,retained+at-BASIC_INPUT_OFFSET,n); *done=n;
#else
    (void)at; (void)out; (void)n;
#endif
    return MEMORY_BANK_OK;
}
static unsigned char write_object(unsigned char id,unsigned int at,const unsigned char* in,
    unsigned int n,unsigned int* done) {
    (void)id; *done=0;
#ifdef _6502
    if(write_fault) { write_fault=0; return MEMORY_BANK_BAD_RANGE; }
    if(at<BASIC_INPUT_OFFSET || at-BASIC_INPUT_OFFSET>BASIC_INPUT_BYTES-n) return MEMORY_BANK_BAD_RANGE;
    memcpy(retained+at-BASIC_INPUT_OFFSET,in,n); *done=n;
#else
    (void)at; (void)in; (void)n;
#endif
    return MEMORY_BANK_OK;
}
void* app_overlay_load(const char* path,unsigned char kind,unsigned int n,const unsigned int* exact) {
    (void)path; (void)kind; (void)n; (void)exact; return 0;
}
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* text) { (void)text; }
void bdos_exit(unsigned char code) { (void)code; }
static void reset(void) {
    state_store=9; event_head=event_tail=0; event_lost=0;
    incoming_at=incoming_count=read_fault=write_fault=0;
    char_head=char_tail=break_pending=0;
#ifdef _Z80
    basic_mouse_reset();
#endif
    app_input_reset(&observed); app_input_begin_frame(&observed);
}
static void buttons(unsigned char first,unsigned char second) {
    incoming[0].type=incoming[1].type=INPUT_ADAPTER_MSG_MOUSE_BTN;
    incoming[0].device=incoming[1].device=INPUT_ADAPTER_DEV_MOUSE;
    incoming[0].value_hi=incoming[1].value_hi=0;
    incoming[0].value_lo=first; incoming[1].value_lo=second;
    incoming_count=2;
}
static unsigned char loss(const os_input_event_t* e) {
    return e->type==INPUT_ADAPTER_MSG_STATUS && !e->device &&
        e->value_lo==INPUT_ADAPTER_STATUS_INPUT_LOST && !e->value_hi;
}
static void test(void) {
    os_input_event_t out;
    services.input_poll=poll_input; services.mem_bank_object_read=read_object;
    services.mem_bank_object_write=write_object;
    reset();
    /* Leave a full queue. Capture drops its uncertain backlog, then receives
     * a fresh right-button state within the same bounded capture batch. */
#ifdef _6502
    event_head=BASIC_INPUT_BYTES-4;
#else
    event_head=31;
#endif
    buttons(1,2);
    CHECK(event(&out) && loss(&out)); app_input_apply(&observed,&out);
    CHECK(event(&out) && out.type==INPUT_ADAPTER_MSG_MOUSE_BTN && out.value_lo==2);
    app_input_apply(&observed,&out);
    CHECK(!event(&out) && observed.input_lost && observed.buttons==2);
#ifdef _6502
    reset(); buttons(1,4); write_fault=1;
    CHECK(event(&out) && loss(&out)); app_input_apply(&observed,&out);
    CHECK(event(&out) && out.value_lo==4); app_input_apply(&observed,&out);
    CHECK(!event(&out) && observed.input_lost && observed.buttons==4);
    reset(); buttons(1,0); incoming_count=1; CHECK(capture_one()); read_fault=1;
    CHECK(event(&out) && loss(&out));
    CHECK(!event(&out));
#endif
    reset(); buttons(1,0);
    CHECK(event(&out) && !loss(&out) && out.value_lo==1);
    CHECK(event(&out) && !loss(&out) && !out.value_lo);
    CHECK(!event(&out));
    frontend_input_finished=1;
}
void frontend_input_stop(void) {}
#ifdef FRONTEND_INPUT_Z80
void system_main(void) { test(); frontend_input_stop(); }
#else
int main(void) {
    test(); frontend_input_stop();
    if(frontend_input_failure) { printf("Frontend input failure at %u\n",frontend_input_failure); return 1; }
    puts("PASS: frontend input loss ordering, bank faults and fresh button state"); return 0;
}
#endif
