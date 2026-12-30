/* Diagnostic-only entrypoint, compiled with the production renderer/controls.
 * No UART inside measured work. Host times BEGIN/END line receipt; DATA is
 * emitted afterwards. Setup, mode clears, overlays and warmup are excluded.
 * Alternating 40,40R,40R,40 limits order effects; each trial resets the world.
 * Synthetic held input exercises the real sampler, not adapter transmission. */
#include "app_serial_debug.h"
unsigned char rc_bench_id,rc_bench_active;
static void bench_out(const char* s) {
    if(!app_serial_debug_write(s,65535u)) done=1;
}
static void bench_hex(unsigned int value) {
    static const char digits[]="0123456789ABCDEF";
    char s[5];unsigned char i;
    for(i=0;i<4;++i) {s[3-i]=digits[value&15];value>>=4;}
    s[4]=0;bench_out(s);
}
static void bench_marker(const char* kind) {
    bench_out("RB ");bench_out(kind);bench_out(" ");bench_hex(rc_bench_id);bench_out("\n");
}
static unsigned char bench_cancel(void) {
    if(rc_menu_actions&APP_ACTION_QUIT) done=1;
    return done;
}
void transient_main(void) {
    unsigned char i,n,steps,event,dirty;
    unsigned int start_video,start_frames,elapsed_video,completed;
    rc_command command;
    rc_controls_init();
#ifndef RC_BENCH2
    rc_audio_init();
#endif
    paused=autopilot=half_clear=0;
    rc_frames=0;budget=255;detail=0;rc_column_half=0;
#ifdef RC_BENCH2
    app_puts("RAYBNCH2: A vs B; Q/Ctrl-C cancels\n");
#else
    app_puts("RAYBENCH r9: hands off; Q/Ctrl-C cancels\n");
#endif
    if(!app_graphics_capture(&session,APP_GRAPHICS_OWN_PSG)) return;
    rc_columns_capture();
#ifdef RC_BENCH2
    tile_capture();
    fixed_fields[0]=fixed_fields[1]=turn_frames[0]=turn_frames[1]=0;
#endif
    if(!app_bitmap_clear(1,checkpoint)) goto bench_cleanup;
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR,0x10);
    for(i=0;i<16;++i) {
        app_platform_vera_write_reg(3,(unsigned char)palette[i]);
        app_platform_vera_write_reg(3,(unsigned char)(palette[i]>>8));
    }
    app_vera_set_bitmap_mode(0x10000UL);
    if(!rc_engine_load()) {done=1;goto bench_cleanup;}
    for(rc_bench_id=0;rc_bench_id<8 && !done;++rc_bench_id) {
#ifdef RC_BENCH2
        rc_controls_init();
        tile_mode=(rc_bench_id&3)==1 || (rc_bench_id&3)==2;
        tile_setup();
#elif defined(RC_PLAN_BENCH)
        /* Both paths are dense bitmap 40. The default B uses even rows only. */
        rc_controls_init();rc_muted=1;
        rc_wall_plan=(rc_bench_id&3)==1 || (rc_bench_id&3)==2;
#else
        rc_controls_init();rc_muted=1;detail=(rc_bench_id&3)==1 || (rc_bench_id&3)==2?2:0;
        half_clear=rc_column_half=(unsigned char)(detail==2);
#endif
        /* The original diagnostic keeps the HUD/minimap. The A/B microbenchmark
         * omits those and the muted effect driver equally from both paths. */
        budget=255;if(!app_bitmap_clear(1,checkpoint)) break;
        rc_scene=RC_PLAY_SCENE;rc_game_new(&rc_world,&rc_camera);
#ifdef RC_BENCH2
        budget=0;fresh=1;render();
#ifdef RC_PATTERN_TILES
        text(2,2,tile_mode?"B  GLYPH 40":"A  BITMAP 40",15);
#else
        text(2,2,tile_mode?"B  TILE 40":"A  BITMAP 40",15);
#endif
#else
        cached_health=cached_kills=cached_state=cached_key=cached_notice=cached_damage=255;
        budget=0;settings();hud();minimap(1);fresh=1;render();
#endif
        if(done) break;
        /* Warmup consumes the mode-entry clear and establishes angle 96. */
        rc_timing_active=0;rc_timing_reset();rc_dropped_steps=0;
        text(2,0,rc_bench_id<4?"BENCH: FIXED POSES":"BENCH: HELD TURN",15);
        budget=0;start_frames=rc_frames;completed=0;
        bench_marker("BEGIN");if(done) break;
        rc_clock();start_video=rc_video_frames;
        rc_bench_active=1;
        if(rc_bench_id<4) {
            for(n=0;n<32 && !bench_cancel();++n) {
                rc_camera.angle=(unsigned char)(96+((n+1)&7));
                rc_camera.y=(int16_t)(3200-(unsigned int)((n+1)&3)*32);
                render();++completed;
            }
        } else {
            rc_timing_reset();rc_input.snes[0]=APP_SNES_RIGHT;rc_timing_active=1;
            while(completed<32 && !bench_cancel()) {
                steps=dirty=0;
                while(steps<8 && completed<32 && rc_command_next(&command)) {
                    ++steps;++completed;
                    rc_camera.angle=(unsigned char)((rc_camera.angle+command.turn)&127);
                    rc_walk(&rc_camera,command.forward,command.strafe,command.speed);
                    event=rc_game_tick(&rc_world,&rc_camera,command.fire,command.use);
                    if(event&2) rc_hit_pending=1;
#ifndef RC_BENCH2
                    if(event&4) damage_direction=rc_damage_direction(&rc_camera,&rc_world.enemies[rc_world.attacker]);
                    rc_audio_event(event,rc_world.state);
                    hud();minimap(0);
#endif
                    dirty=1;
                    budget=1;checkpoint();budget=0;
                    if(bench_cancel()) break;
                }
                if(dirty && !done) render();
                if(completed<32 && !done && !rc_wait_video()) done=1;
            }
        }
        rc_timing_active=rc_bench_active=0;rc_clock();elapsed_video=rc_video_frames-start_video;
        bench_marker("END");
#ifdef RC_BENCH2
        if(rc_bench_id<4) fixed_fields[tile_mode]+=elapsed_video;
        else turn_frames[tile_mode]+=rc_frames-start_frames;
#endif
        bench_out("RB DATA ");bench_hex(rc_bench_id);
        bench_out(" frames=");bench_hex(rc_frames-start_frames);
        bench_out(" steps=");bench_hex(completed);
        bench_out(" video=");bench_hex(elapsed_video);
        bench_out(" dropped=");bench_hex(rc_dropped_steps);
        bench_out(" angle=");bench_hex(rc_camera.angle);
        bench_out(" health=");bench_hex(rc_world.health);bench_out("\n");
        rc_input.snes[0]=0;rc_timing_reset();
    }
#ifdef RC_BENCH2
    /* Fixed poses: both render 64 pictures, fewer video ticks wins.
     * Paced turns: both run 64 commands, more completed pictures wins. */
    if(!done) {
        tile_mode=2;tile_setup();
        rc_game_new(&rc_world,&rc_camera);
        budget=255;fresh=1;
        if(app_bitmap_clear(1,checkpoint)) {
            render();
            text(1,0,"A: BITMAP",15);text(21,0,"B: TILES",15);
            text(1,23,"64 POSES: VIDEO TICKS (LESS)",14);
            text(1,26,"64 TURNS: FRAMES (HIGHER)",14);
            for(i=0;i<2;++i) {
                number(3+i*20,24,fixed_fields[i]);
                number(3+i*20,27,turn_frames[i]);
            }
            bench_out("RB COMPARE\n");
            start_video=rc_video_frames;
            while((unsigned int)(rc_video_frames-start_video)<360 && !bench_cancel())
                if(!rc_wait_video()) {done=1;break;}
        }
    }
#endif
bench_cleanup:
#ifdef RC_BENCH2
    tile_restore();
#endif
    rc_timing_active=rc_bench_active=0;
#ifndef RC_BENCH2
    rc_audio_stop();
#endif
    rc_columns_restore();app_graphics_restore(&session);
    app_puts(done?"RAYBENCH: cancelled\n":"RAYBENCH: complete\n");
}
