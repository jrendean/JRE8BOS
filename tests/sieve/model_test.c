#include "../../src/apps/diag/app_sieve.h"
#include <assert.h>
#include <stdio.h>
static unsigned int polls,abort_at;
unsigned char app_sieve_checkpoint(void){return ++polls==abort_at;}
#ifdef SIEVE_Z80_TEST
volatile unsigned int sieve_test_failure;
volatile unsigned char sieve_test_finished;
void sieve_test_stop(void){for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){sieve_test_failure=__LINE__;sieve_test_stop();}} while(0)
#endif
/* Trial division is an independent correctness oracle, not a second sieve. */
static unsigned char prime(unsigned int n) {
    unsigned int p;
    if(n<2) return 0;
    for(p=2;p*p<=n;++p) if(n%p==0) return 0;
    return 1;
}
static void check(unsigned char native) {
    unsigned int i,full_polls;
    polls=abort_at=0;
    assert((native?app_sieve_native():app_sieve_c())==APP_SIEVE_PRIMES);
    assert(polls>256);
    full_polls=polls;
    for(i=1;i<APP_SIEVE_SIZE;++i) assert(app_sieve_flags[i]==prime(i*2+1));
    /* Cancellation during initialization, marking and count phases. */
    for(i=1;i<=3;++i) {
        polls=0;abort_at=i==1?1:i==2?150:full_polls-1;
        assert((native?app_sieve_native():app_sieve_c())==0 && polls==abort_at);
    }
}
static void run(void){check(0);
#ifdef SIEVE_NATIVE_TEST
check(1);check(1);
#endif
}
#ifdef SIEVE_Z80_TEST
void system_main(void){run();sieve_test_finished=1;sieve_test_stop();}
#else
int main(void){run();puts("PASS: sieve prime bitmap, count, cancellation and repeat");return 0;}
#endif
