#include "app_common.h"
#include "app_sieve.h"
#include "app_control.h"
#include "app_frame.h"
#ifndef SIEVE_PROFILE
#define SIEVE_PROFILE baseline
#endif
#define SIEVE_STRING_(x) #x
#define SIEVE_STRING(x) SIEVE_STRING_(x)
/* Shared VERA polling and UART marker transports are reused, not reimplemented.
 * No serial output occurs between marker edges. Timing includes checkpoints,
 * pass dispatch and prime-count verification; excludes loading/output/sync. */
void app_bench_marker_init(void);
void app_bench_marker_start(void);
void app_bench_marker_stop(void);
unsigned char app_sieve_active,app_sieve_backend,app_sieve_trial;
unsigned int app_sieve_frames;
static unsigned int silent_polls;
static unsigned char clock_failed;
unsigned char app_sieve_checkpoint(void) {
    if(app_frame_next(1,0)==APP_FRAME_OK) {
        silent_polls=0;
        if(++app_sieve_frames==0) clock_failed=1;
        if(!(app_sieve_frames&7)) app_control_poll_abort();
    } else if(++silent_polls>=4096U) clock_failed=1;
    return clock_failed || app_control_aborted();
}
static unsigned char measure(unsigned int passes) {
    unsigned int i,count=0;
    if(app_frame_wait(60000U,app_control_poll_abort)!=APP_FRAME_OK) return 0;
    /* Synchronize once to a fresh edge, then consume that edge before counting. */
    app_frame_next(1,0);app_sieve_frames=silent_polls=0;clock_failed=0;
    app_bench_marker_start();app_sieve_active=1;
    for(i=0;i<passes;++i) {
        count=app_sieve_backend?app_sieve_native():app_sieve_c();
        if(count!=APP_SIEVE_PRIMES) break;
    }
    app_sieve_checkpoint();app_sieve_active=0;app_bench_marker_stop();
    if(app_control_aborted() || clock_failed || i!=passes || !app_sieve_frames) return 0;
    app_puts(app_sieve_backend?"ASM":"C");app_put_dec16(app_sieve_trial);
    app_puts(" primes=");app_put_dec16(count);
    app_puts(" frames=");app_put_dec16(app_sieve_frames);app_puts(" OK\n");
    return 1;
}
void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];char* argv[APP_MAX_ARGS];
    unsigned int passes=32;
    int argc=app_get_args(buffer,argv,APP_MAX_ARGS);
    if(argc>2 || (argc==2 && (!app_parse_number_arg(argv[1],&passes) || !passes || passes>256))) {
        app_puts("Usage: SIEVE [passes 1..256; default 32]\n");app_exit(1);return;
    }
    app_bench_marker_init();
#ifdef _Z80
    app_puts("SIEVE v1 Z80");
#else
    app_puts("SIEVE v1 6502");
#endif
    app_puts(" profile=" SIEVE_STRING(SIEVE_PROFILE));
    app_puts(" n=8192 passes=");app_put_dec16(passes);app_puts(" bytes=4096 clock=VSYNC\n");
    for(app_sieve_trial=1;app_sieve_trial<=2;++app_sieve_trial) {
        for(app_sieve_backend=0;app_sieve_backend<2;++app_sieve_backend) {
            if(!measure(passes)) {
                app_puts(app_control_aborted()?"SIEVE aborted\n":"SIEVE FAIL (count or clock)\n");
                app_exit(1);return;
            }
        }
    }
    app_exit_success();
}
