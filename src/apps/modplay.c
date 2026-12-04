#include "app_common.h"
#include "app_control.h"
#include "app_resource.h"
#include "app_mod.h"
#include "app_pcm.h"
#include "app_frame.h"
#ifdef _Z80
#define MODPLAY_RATE 6
#define MODPLAY_HZ 2289
#else
#define MODPLAY_RATE 8
#define MODPLAY_HZ 3052
#endif
/* Initialized DATA avoids overflowing the native Z80 high-BSS area. No private
 * memory mapper, FAT implementation or BASIC overlays are used. */
static app_mod_song song={{{{1}}}};
static unsigned char object=255,frames,reads;
static unsigned char block[APP_PCM_BLOCK];
static char arguments[APP_INPUT_BUFFER];
static char* argv[APP_MAX_ARGS];
unsigned char modplay_running; /* Native guest timing/underrun observation. */
static unsigned char source(unsigned long at,unsigned char* data,unsigned int n) {
    if(at>65535UL || n>65535U-(unsigned int)at) return 0;
    if(!modplay_running && ++reads==32) {
        reads=0;if(app_control_poll_abort()) return 0;
    }
    return app_resource_read(object,(unsigned int)at,data,n);
}
static unsigned char store(unsigned long at,const unsigned char* data,unsigned int n) {
    if(at>65535UL || n>65535U-(unsigned int)at) return 0;
    return app_resource_write(object,(unsigned int)at,data,n);
}
static unsigned char cancel(void) {
    if(app_frame_next(1,0)==APP_FRAME_OK && ++frames>=6) {
        frames=0;return app_control_poll_abort();
    }
    return app_control_aborted();
}
void transient_main(void) {
    unsigned char n,started=0,failed=0;
    unsigned int remaining=0,prefill=0,waits=60000U;
    memory_bank_object_info_t info;
    app_resource_status_t status;
    if(app_get_args(arguments,argv,APP_MAX_ARGS)!=2) {
        app_puts("MODPLAY <file.mod>\n4-channel M.K.; under 64 KiB; low-rate mono proof player\n");goto done;
    }
    app_puts("MODPLAY: loading; Ctrl-C stops\n");
    status=app_resource_load_file(argv[1],&object);
    if(status!=APP_RESOURCE_OK) {
        if(status!=APP_RESOURCE_ABORTED) {app_puts(app_resource_status_text(status));app_putc('\n');failed=1;}
        goto done;
    }
    if(app_mem_bank_object_get(object,&info)!=MEMORY_BANK_OK || !app_mod_open(&song,info.size,MODPLAY_RATE,source)) {
        if(!app_control_aborted()) {app_puts("MODPLAY: invalid/truncated or unsupported MOD/effects\n");failed=1;}
        goto done;
    }
    if(app_control_poll_abort()) goto done;
    app_puts("MODPLAY: preparing low-rate sample copies\n");
    if(!app_mod_prepare(&song,source,store,app_control_poll_abort)) {
        if(!app_control_aborted()) failed=1;goto done;
    }
    if(!app_pcm_begin(12)) {app_puts("MODPLAY: PCM busy/unavailable\n");failed=1;goto done;}
    app_puts("MODPLAY: playing ");app_put_dec16(MODPLAY_HZ);app_puts(" Hz mono; Ctrl-C exits\n");
    for(;;) {
        if(cancel()) break;
        if(started && !app_pcm_low()) {
            if(!--waits) {app_puts("MODPLAY: PCM FIFO timeout\n");failed=1;break;}
            continue;
        }
        waits=60000U;
        if(!remaining) {remaining=app_mod_tick(&song,source);if(!remaining) {failed=song.error;break;}}
        n=remaining>APP_PCM_BLOCK?APP_PCM_BLOCK:(unsigned char)remaining;
        if(!app_pcm_mix(song.voice,block,n,source)) {app_puts("MODPLAY: sample read failed\n");failed=1;break;}
        if(started && app_pcm_empty()) {app_puts("MODPLAY: PCM underrun\n");failed=1;break;}
        app_platform_vera_pcm_write(block,n);remaining-=n;
        if(!started) {prefill+=n;if(prefill>=1024) {app_pcm_rate(MODPLAY_RATE);started=modplay_running=1;}}
    }
    modplay_running=0;
    if(!started && prefill && !failed && !app_control_aborted()) {app_pcm_rate(MODPLAY_RATE);started=1;}
    if(started && !failed && !app_control_aborted()) {
        /* A full FIFO drains within 1.8 s at the slower rate; keep cancellation and
         * a finite timeout even if the installed VERA rate register is broken. */
        unsigned int polls=60000U;
        while(!app_pcm_empty() && polls && !cancel()) --polls;
        if(!polls) failed=1;
    }
done:
    modplay_running=0;app_pcm_stop();
    if(object!=255) app_resource_release(object);
    app_puts(failed?"MODPLAY failed; audio stopped\n":"MODPLAY stopped\n");app_exit(failed?1:0);
}
