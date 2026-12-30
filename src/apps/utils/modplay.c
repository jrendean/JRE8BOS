#include "app_common.h"
#include "app_control.h"
#include "app_resource.h"
#include "app_mod.h"
#include "app_pcm.h"
#include "app_frame.h"
#include "app_mod_ui.h"
#include "app_file_picker.h"
#ifndef MODPLAY_RATE
#ifdef _Z80
#define MODPLAY_RATE 24
#else
#define MODPLAY_RATE 52
#endif
#endif
#if MODPLAY_RATE < 1 || MODPLAY_RATE > 128
#error MODPLAY_RATE_must_be_1_to_128
#endif
#define MODPLAY_HZ ((unsigned int)((25000000UL*MODPLAY_RATE+32768UL)/65536UL))
/* Initialized DATA avoids overflowing the native Z80 high-BSS area. No private
 * memory mapper, FAT implementation or BASIC overlays are used. */
#ifdef __CC65__
#pragma data-name(push,"BANKDATA")
#endif
/* Keep the song-owned voice caches below the bank window: OS reads can fill
 * them directly rather than bouncing every cache through 128-byte workspace. */
#ifdef _Z80
extern app_mod_song modplay_song;
#define song modplay_song
#else
static app_mod_song song={{{(unsigned char*)1}}};
unsigned char modplay_song_end=1; /* Low-RAM placement gate, includes all caches. */
#endif
#ifdef __CC65__
#pragma data-name(pop)
#endif
app_resource_file modplay_file; /* Native guest ownership/compaction observation. */
const unsigned char modplay_preparation_shift=APP_MOD_PREPARE_SHIFT;
const unsigned char modplay_channels=APP_PCM_CHANNELS;
static unsigned char frames,reads,paused,restart,stopped,volume,controls_ready,started;
/* BSS is reset even on a cached shell launch; initialized DATA is not. */
static unsigned int capacity; /* Guaranteed FIFO space in frames, single producer. */
/* Command parsing ends before mixing starts; share their scratch storage. */
static union {char arguments[APP_INPUT_BUFFER];unsigned char block[APP_PCM_BLOCK*APP_PCM_CHANNELS];} workspace;

static char* argv[3];
static char selected_path[OS_PATH_MAX];
void* app_aux_overlay_load(const char*,unsigned char,unsigned int,const unsigned int*);
#ifdef _Z80
#define GAIN_MODULE_BYTES 3072U
#else
#define GAIN_MODULE_BYTES 1664U
#endif
static const unsigned int gain_exact[4]={GAIN_MODULE_BYTES,0x1000U,0x1000U+GAIN_MODULE_BYTES,0};
unsigned char modplay_running; /* Native guest timing/underrun observation. */
static unsigned char source(unsigned long at,unsigned char* data,unsigned int n) {
    if(!controls_ready && ++reads==32) {
        reads=0;if(app_control_poll_abort()) return 0;
    }
    return app_resource_file_read(&modplay_file,at,data,n);
}
static unsigned char store(unsigned long at,const unsigned char* data,unsigned int n) {
    return app_resource_file_write(&modplay_file,at,data,n);
}
static unsigned char cancel(void) {
    static os_input_event_t event;
    static unsigned char key;
    if(app_frame_next(1,0)==APP_FRAME_OK) {
        app_mod_ui_request();
        /* One transfer per two VSYNCs, only above the FIFO low watermark.
         * Keep the deadline pending when audio needs that time instead. */
        if(++frames>=2) {
            frames=1;
            if(paused || !app_pcm_low()) {
                frames=0;
                if(os->input_poll(&event)) {
                    if(app_control_event_is_abort(&event)) stopped=1;
                    if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR && event.device==INPUT_ADAPTER_DEV_KEYBOARD) {
                        key=event.value_lo|32; /* Fold letters; SPACE/+/- retain their values. */
                        if(key=='q') stopped=1;
                        else if(key==' ' || key=='p') {
                            paused^=1;app_pcm_rate(paused || !started?0:MODPLAY_RATE);
                        } else if(key=='r') restart=1;
                        else if(key=='+' || key=='-') {
                            if(key=='-') {if(volume) --volume;}
                            else if(volume<15) ++volume;
                            app_pcm_volume(volume);
                        }
                    }
                }
                app_mod_ui_controls(paused,volume);
            }
        }
    }
    return stopped | app_control_aborted();
}
void transient_main(void) {
    /* Single session, no recursion: fixed scratch saves software-stack traffic
     * on cc65. Startup clears BSS on every cached launch too. */
    static unsigned char n,failed,ending,quiet;
    static unsigned int remaining,prefill,waits;
    static app_resource_status_t status;
    waits=60000U;
    if(app_get_version()<0x002F) {app_puts("Needs ABI 002F\n");failed=1;goto done;}
    n=(unsigned char)app_get_args(workspace.arguments,argv,3);
    if(n>1 && argv[n-1][0]=='/' && (argv[n-1][1]|32)=='q' && !argv[n-1][2]) {
        quiet=1;--n;
    }
    if(n==1) {
        selected_path[0]=0;
        n=app_file_picker(selected_path,"*.MOD",1);
        if(n!=APP_PICKER_SELECTED) {
            if(n==APP_PICKER_ERROR) {app_puts("MODPLAY: cannot load OS/FPICK.OVL\n");failed=1;}
            goto done;
        }
        argv[1]=selected_path;
    } else if(n!=2) {
        app_puts("MODPLAY [file.mod] [/Q]\n");goto done;
    }
    /* The picker and immutable gain maps lease the same auxiliary window in
     * successive phases. No browsing is allowed while PCM owns these maps. */
    if(!app_aux_overlay_load("A:/OS/PCMGAIN.OVL",14,2,gain_exact)) {
        app_puts("MODPLAY: cannot load OS/PCMGAIN.OVL\n");failed=1;goto done;
    }
    app_puts("MODPLAY: loading\n");
    status=app_resource_file_load(argv[1],&modplay_file);
    if(status!=APP_RESOURCE_OK) {
        if(status!=APP_RESOURCE_ABORTED) {app_puts(status==APP_RESOURCE_TOO_LARGE?"MODPLAY: file too large ":"MODPLAY: load error ");app_put_dec16(status);app_putc('\n');failed=1;}
        goto done;
    }
    if(!app_mod_open(&song,modplay_file.size,MODPLAY_RATE,source)) {
        if(!app_control_aborted()) {app_puts("MODPLAY: truncated/unsupported\n");failed=1;}
        goto done;
    }
    if(app_control_poll_abort()) goto done;
    app_puts("MODPLAY: preparing\n");
    if(!app_mod_prepare(&song,source,store,app_control_poll_abort)) {
        if(!app_control_aborted()) failed=1;goto done;
    }
    if(!app_resource_file_trim(&modplay_file,song.sample[30].source+song.sample[30].length)) {failed=1;goto done;}
    volume=12;
    if(!app_pcm_begin(volume)) {app_puts("MODPLAY: PCM busy\n");failed=1;goto done;}
    if(!quiet) app_mod_ui_begin();
    app_puts("MODPLAY: playing ");app_put_dec16(MODPLAY_HZ);app_puts(" Hz stereo\n");
    controls_ready=1;
    for(;;) {
        if(cancel()) break;
        if(restart) {
            /* Reuse prepared RAM samples. A paused restart stays paused. */
            app_pcm_stop();app_pcm_begin(volume);app_mod_restart(&song);
            remaining=prefill=capacity=0;started=ending=modplay_running=restart=0;
            waits=60000U;
        }
        if(paused) {modplay_running=0;if(!quiet) app_mod_ui_step(&song);continue;}
        if(ending) {
            if(!started && prefill) {app_pcm_rate(MODPLAY_RATE);started=1;}
            if(!started || app_pcm_empty()) break;
            if(!quiet) app_mod_ui_step(&song);
            if(!--waits) {failed=1;break;}
            continue;
        }
        modplay_running=started;
        if(!capacity) {
            if(started && !app_pcm_low()) {
                if(!quiet) app_mod_ui_step(&song);
                if(!--waits) {app_puts("MODPLAY: PCM FIFO timeout\n");failed=1;break;}
                continue;
            }
            /* AFLOW means <1024 of 4096 bytes occupied: at least 3072 free.
             * Consumption can only increase that space. Track this guaranteed
             * credit instead of waiting at the low watermark after every block.
             * No FIFO-full writes or estimated wall-clock occupancy needed. */
            capacity=3072U/APP_PCM_CHANNELS;
        }
        waits=60000U;
        if(!remaining) {
            remaining=app_mod_tick(&song,source);
            if(!remaining) {
                failed=song.error;if(failed) break;
                ending=1;modplay_running=0;continue;
            }
        }
        n=remaining>APP_PCM_BLOCK?APP_PCM_BLOCK:(unsigned char)remaining;
        if(n>capacity) n=(unsigned char)capacity;
        if(!app_pcm_mix(song.voice,workspace.block,n,source)) {
            if(!app_control_aborted()) {app_puts("MODPLAY: read failed\n");failed=1;}
            break;
        }
        if(started && app_pcm_empty()) {app_puts("MODPLAY: underrun\n");failed=1;break;}
        app_platform_vera_pcm_write_planar(workspace.block,n);remaining-=n;capacity-=n;
        if(!started) {prefill+=n;if(prefill>=3072U/APP_PCM_CHANNELS) {app_pcm_rate(MODPLAY_RATE);started=modplay_running=1;}}
    }
done:
    modplay_running=0;app_pcm_stop();
    if(!quiet) app_mod_ui_end();
    app_resource_file_release(&modplay_file);
    app_puts(failed?"MODPLAY failed\n":"MODPLAY stopped\n");app_exit(failed?1:0);
}
