#include "basic_runtime.h"
#include "basic_value.h"
#include "basic_io.h"
#include "app_input.h"
#include "app_graphics_session.h"
#include "app_vera_audio.h"
#include "app_psg_presets.h"
#include "app_platform_vera.h"
#include "app_frame.h"
#include "app_bitmap.h"
#include <string.h>

typedef basic_device_state device_state;
typedef char device_state_fits[(sizeof(device_state)<=BASIC_STATE_BYTES)?1:-1];
static device_state state;
static basic_runtime* current;
static unsigned char checkpoint(void) {
    if(current->interpreter.host.cancel && current->interpreter.host.cancel()) {
        current->interpreter.error=BASIC_BREAK; return 1;
    }
    return 0;
}
static void stop(basic_runtime* r) {
    app_psg_effect_stop(&state.effect);
    if(state.display.captured) app_graphics_restore(&state.display);
    else if(r->audio) app_vera_psg_stop_all();
    r->graphics=r->audio=0;
}
static unsigned char coordinate(int x,int y) { return (unsigned int)x<320 && (unsigned int)y<240; }
static void palette(unsigned char index,unsigned int rgb) {
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR+(unsigned int)index*2,0x10);
    app_platform_vera_write_reg(3,(unsigned char)rgb);
    app_platform_vera_write_reg(3,(unsigned char)(rgb>>8));
}
static void poll(basic_runtime* r) {
    os_input_event_t event; unsigned int count=BASIC_INPUT_BYTES/sizeof(os_input_event_t);
    app_input_begin_frame(&state.input);
    do {
        if(!r->event(&event)) break;
        app_input_apply(&state.input,&event);
        if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR && event.device==0 && event.value_lo==3) {
            r->interpreter.error=BASIC_BREAK; break;
        }
    } while(--count); /* At most 2048 events, including a full retained ring. */
}
#ifdef __CC65__
#pragma register-vars (on)
#endif
static void execute(register basic_runtime* r) {
    static const unsigned int colors[16]={0,0x00A,0x0A0,0x0AA,0xA00,0xA0A,0xA50,0xAAA,
                                         0x555,0x55F,0x5F5,0x5FF,0xF55,0xF5F,0xFF5,0xFFF};
    register basic* b=&r->interpreter; int v[5]; unsigned char n,valid=1; register unsigned char i;
    const char *name,*resume=0; register const char *scan;
    static const char names[]="POLL\0FRAME\0SCREEN\0CLS\0COLOR\0PSET\0LINE\0PALETTE\0SOUND\0MUTE\0EFFECT\0";
    /* Keep dispatch reads explicit for the Z80 compiler's switch optimizer. */
    volatile unsigned char command=0;
    current=r;
    b->host.read=basic_store_read; b->host.write=basic_store_write;
    if(r->service_ready) {
        if(!basic_store_read(b,r->service_store,BASIC_STATE_OFFSET,(char*)&state,sizeof state)) {
            if(r->graphics || r->audio) app_graphics_recover_console();
            r->graphics=r->audio=r->service_ready=0; b->error=BASIC_IO; return;
        }
    } else { memset(&state,0,sizeof state); state.color=15; }
    if(r->service_operation) {
        if(r->service_operation==2) b->error=BASIC_IO;
        stop(r);
    }
    else for(;;) {
        name=names; command=1;
        while(*name && !basic_word(b,name)) { while(*name++) {} ++command; }
        if(!*name) {
            if(resume) b->cursor=resume; else b->error=BASIC_SYNTAX;
            break;
        }
        if(command>=8) ++command; /* CIRCLE now runs in the file/media role. */
        if(resume) {
            /* Functions/string operands require the engine's preparation pass.
             * Scalar/array integer arguments can stay in this overlay. */
            scan=b->cursor;
            while(*scan && *scan!=':' && *scan!='"' && *scan!='$' &&
                  !(basic_letter(*scan) && basic_letter(scan[1]))) ++scan;
            if(*scan && *scan!=':') { b->cursor=resume; break; }
        }
        n=basic_arguments(b,v,5);
        if(!b->error && !basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
        if(!b->error) {
            if(command==1 || command==11) valid=n==0;
            else if(command==2 || command==4) valid=n<=1;
            else if(command==3 || command==5) valid=n==1;
            else if(command==6) valid=n==2 || n==3;
            else if(command==7) valid=n==4 || n==5;
            else if(command==8) valid=n==3 || n==4;
            else if(command==9 || command==12) valid=n==2;
            else if(command==10) valid=n>=3;
            else valid=0;
            if(!valid) b->error=BASIC_SYNTAX;
        }
        if(!b->error && command>=4 && command<=9 && !r->graphics) b->error=BASIC_UNSUPPORTED;
        if(!b->error) switch(command) {
        case 1: poll(r); break;
        case 2:
            if(n==0) v[0]=1;
            if(v[0]<1 || v[0]>60) { b->error=BASIC_RANGE; break; }
            for(i=0;i<(unsigned char)v[0] && !b->error;++i) {
                n=app_frame_wait(4096u,checkpoint);
                if(n==APP_FRAME_TIMEOUT) b->error=BASIC_FRAME_TIMEOUT;
                else if(n==APP_FRAME_OK) app_psg_effect_tick(&state.effect,1);
            }
            break;
        case 3:
            if(v[0]<0 || v[0]>1) { b->error=BASIC_RANGE; break; }
            if(!v[0]) stop(r);
            else if(!r->graphics) {
                if(!app_graphics_capture(&state.display,APP_GRAPHICS_OWN_PSG|APP_GRAPHICS_FOUR_SPRITES)) { b->error=BASIC_IO; break; }
                r->graphics=5; state.color=15;
                state.background=0;
                if(!app_bitmap_clear(0,checkpoint)) break;
                for(i=0;i<16;++i) palette(i,colors[i]);
                app_vera_set_bitmap_mode(0x10000UL);
            }
            break;
        case 4:
            if(n==0) v[0]=0;
            if(v[0]<0 || v[0]>15) b->error=BASIC_RANGE;
            else {
                r->graphics|=4; state.background=(unsigned char)v[0];
                (void)app_bitmap_clear((unsigned char)v[0],checkpoint);
            }
            break;
        case 5:
            if(v[0]<0 || v[0]>15) b->error=BASIC_RANGE;
            else state.color=(unsigned char)v[0];
            break;
        case 6: case 7:
            i=command==6?2:4;
            if(n==i) v[i]=state.color;
            if(!coordinate(v[0],v[1]) || v[i]<0 || v[i]>15 ||
               (command==7 && !coordinate(v[2],v[3]))) { b->error=BASIC_RANGE; break; }
            if(command==6) app_bitmap_pixel(v[0],v[1],(unsigned char)v[2]);
            else (void)app_bitmap_line(v[0],v[1],v[2],v[3],(unsigned char)v[4],checkpoint);
            break;
        case 9:
            if(v[0]<0 || v[0]>15 || v[1]<0 || v[1]>4095) b->error=BASIC_RANGE;
            else palette((unsigned char)v[0],(unsigned int)v[1]);
            break;
        case 10:
            if(n<4) v[3]=63; if(n<5) v[4]=3;
            if(v[0]<0 || v[0]>15 || v[1]<0 || v[2]<0 || v[2]>63 ||
               v[3]<0 || v[3]>255 || v[4]<0 || v[4]>3) b->error=BASIC_RANGE;
            else {
                if(state.effect.count && state.effect.channel==(unsigned char)v[0]) app_psg_effect_stop(&state.effect);
                if(!app_vera_psg_set((unsigned char)v[0],(unsigned int)v[1],(unsigned char)v[2],
                                    (unsigned char)v[3],(unsigned char)(v[4]<<6))) b->error=BASIC_RANGE;
                else r->audio=1;
            }
            break;
        case 11: app_psg_effect_stop(&state.effect); app_vera_psg_stop_all(); r->audio=0; break;
        case 12:
            if((unsigned int)v[0]>15 || (unsigned int)v[1]-1U>=3) b->error=BASIC_RANGE;
            else {
                app_psg_effect_start(&state.effect,(unsigned char)v[0],app_psg_preset((unsigned char)v[1]),APP_PSG_PRESET_STEPS);
                r->audio=1;
            }
            break;
        }
        if(b->error || *b->cursor!=':' || checkpoint()) break;
        resume=b->cursor++;
    }
    if(b->error) stop(r);
    for(i=0;i<4;++i) {
        r->values[i]=(state.input.snes[i]>>4)&15;
        r->values[i+4]=state.input.snes[i]&0x0F0F;
    }
    r->values[8]=state.input.mouse_x; r->values[9]=state.input.mouse_y; r->values[10]=state.input.wheel;
    r->values[11]=state.input.buttons; r->values[12]=state.input.input_lost;
    if(!basic_store_write(b,r->service_store,BASIC_STATE_OFFSET,(const char*)&state,sizeof state)) {
        stop(r); r->service_ready=0; b->error=BASIC_IO;
    }
    else r->service_ready=1;
}
const basic_device_api app_overlay_api={{app_overlay_store},execute};
