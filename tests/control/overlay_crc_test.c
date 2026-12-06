#include "app_overlay_crc.h"
#include <assert.h>
#include <stdio.h>
#ifdef CRC_Z80_TEST
volatile unsigned int crc_test_failure;
volatile unsigned char crc_test_finished;
void crc_test_stop(void) {for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){crc_test_failure=__LINE__;crc_test_stop();}} while(0)
#endif
#define CHECK assert
/* Reuse the retained independent bit-serial oracle, not the optimized body. */
#include "../basic/crc.inc"
#ifdef CRC_Z80_TEST
void system_main(void) {crc_tests();crc_test_finished=1;crc_test_stop();}
#else
int main(void) {crc_tests();puts("PASS: CCITT check vector, all bytes/six seeds and 32K rolling oracle");return 0;}
#endif
