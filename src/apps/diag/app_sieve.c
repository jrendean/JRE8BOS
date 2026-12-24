#include "app_sieve.h"
#if defined(__CC65__) && defined(JRE8BOS_APP)
#pragma data-name(push,"BANKDATA")
#endif
/* Rebuilt explicitly every pass, including cached COM relaunches. Initialized
 * low DATA avoids Z80's small fixed high-BSS region; never use it as warm state. */
unsigned char app_sieve_flags[APP_SIEVE_SIZE]={1};
#if defined(__CC65__) && defined(JRE8BOS_APP)
#pragma data-name(pop)
#endif
/* Standard C reference, shared by every CPU. One byte per odd candidate keeps
 * the algorithm/representation identical to the native kernels. p*p skips
 * composites already removed by smaller factors; index stride p skips evens.
 * Polling is part of this instrumented workload, not an upstream drag-race score. */
unsigned int app_sieve_c(void) {
    unsigned int i,p,square,count=1;
    unsigned char budget=32;
    for(i=0;i<APP_SIEVE_SIZE;++i) {
        app_sieve_flags[i]=1;
        if(!--budget) {if(app_sieve_checkpoint()) return 0;budget=32;}
    }
    for(p=3;p<91;p+=2) {
        if(!app_sieve_flags[p>>1]) continue;
        square=p*p;
        for(i=square>>1;i<APP_SIEVE_SIZE;i+=p) {
            app_sieve_flags[i]=0;
            if(!--budget) {if(app_sieve_checkpoint()) return 0;budget=32;}
        }
    }
    for(i=1;i<APP_SIEVE_SIZE;++i) {
        if(app_sieve_flags[i]) ++count;
        if(!--budget) {if(app_sieve_checkpoint()) return 0;budget=32;}
    }
    return count;
}
