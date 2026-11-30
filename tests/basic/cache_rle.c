/* Test-only PackBits-style RLE: flat-RAM codec costs, not a banked loader. */
#include <string.h>
#include <stdio.h>
#ifndef _Z80
#include <sim65.h>
#endif
#include "cache_payload.h"
#define PACKED_BYTES (RAW_BYTES+(RAW_BYTES+127)/128+2)
static unsigned char packed[PACKED_BYTES],decoded[RAW_BYTES];
volatile unsigned int bench_size,bench_failure;
volatile unsigned char bench_phase,bench_finished;
#define CHECK(c) do { if(!(c)) { bench_failure=__LINE__; return; } } while(0)
void bench_copy_begin(void) { bench_phase=1; }
void bench_copy_end(void) { bench_phase=2; }
void bench_encode_begin(void) { bench_phase=3; }
void bench_encode_end(void) { bench_phase=4; }
void bench_decode_begin(void) { bench_phase=5; }
void bench_decode_end(void) { bench_phase=6; }
static unsigned int encode(void) {
    unsigned int i=0,out=0,start,n;
    while(i<RAW_BYTES) {
        n=1; while(n<128 && i+n<RAW_BYTES && raw[i+n]==raw[i]) ++n;
        if(n>=3) { packed[out++]=(unsigned char)(128|(n-1)); packed[out++]=raw[i]; i+=n; }
        else {
            start=i++;
            while(i<RAW_BYTES && i-start<128 &&
                  !(i+2<RAW_BYTES && raw[i]==raw[i+1] && raw[i]==raw[i+2])) ++i;
            n=i-start; packed[out++]=(unsigned char)(n-1);
            memcpy(packed+out,raw+start,n); out+=n;
        }
    }
    return out;
}
static unsigned char decode(void) {
    unsigned int in=0,out=0,n; unsigned char tag;
    while(in<bench_size) {
        tag=packed[in++]; n=(tag&127)+1;
        if(n>RAW_BYTES-out) return 0;
        if(tag&128) { if(in==bench_size) return 0; memset(decoded+out,packed[in++],n); }
        else { if(n>bench_size-in) return 0; memcpy(decoded+out,packed+in,n); in+=n; }
        out+=n;
    }
    return out==RAW_BYTES;
}
#ifdef _Z80
#define START(fn) fn()
#define END(fn,value) fn()
#else
static unsigned long started,copy_cycles,encode_cycles,decode_cycles;
static unsigned long ticks(void) {
    peripherals.counter.select=COUNTER_SELECT_CLOCKCYCLE_COUNTER;
    peripherals.counter.latch=0; return peripherals.counter.value32[0];
}
#define START(fn) do { started=ticks(); fn(); } while(0)
#define END(fn,value) do { fn(); value=ticks()-started; } while(0)
#endif
static void run(void) {
    unsigned char ok;
    START(bench_copy_begin); memcpy(decoded,raw,RAW_BYTES); END(bench_copy_end,copy_cycles);
    CHECK(!memcmp(decoded,raw,RAW_BYTES));
    START(bench_encode_begin); bench_size=encode(); END(bench_encode_end,encode_cycles);
    CHECK(bench_size && bench_size<=PACKED_BYTES);
    memset(decoded,0,sizeof decoded);
    START(bench_decode_begin); ok=decode(); END(bench_decode_end,decode_cycles);
    CHECK(ok && !memcmp(decoded,raw,RAW_BYTES)); bench_finished=1;
}
#ifdef _Z80
void bench_stop(void) { for(;;) {} }
void system_main(void) { run(); bench_stop(); }
#else
int main(void) {
    run(); if(bench_failure) { printf("FAIL RLE %u\n",bench_failure); return 1; }
    printf("RLE raw=%u packed=%u copy=%lu encode=%lu decode=%lu\n",
           RAW_BYTES,bench_size,copy_cycles,encode_cycles,decode_cycles); return 0;
}
#endif
