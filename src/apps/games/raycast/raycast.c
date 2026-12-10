#include "engine.h"
#include "arithmetic.h"
#ifdef RC_FRAME_RAYS
#include "rays.h"
#endif
#include "wall.h"
#include "foreground.h"
#include "columns.h"
#include "render_order.h"
#include "control.h"
#include "audio.h"
#include "app_common.h"
#include "app_control.h"
#include "app_input.h"
#include "app_frame.h"
#include "app_bitmap.h"
#include "app_bitmap_text.h"
#include "app_graphics_session.h"
#include "app_platform_vera.h"
#include "app_psg_effect.h"
#include <string.h>
#ifdef RC_ACTOR_SHAPES
extern const uint8_t rc_actor_body[113];
#ifdef RC_ACTOR_PACK
extern const uint8_t rc_actor_delta[15];
#else
extern const uint8_t rc_actor_chest[113];
#endif
#endif
#define VIEW_Y 32
#define VIEW_H 144
#define RC_OBJECTS (RC_ENEMIES+RC_ITEMS)
#ifndef RC_ROW_LIMIT
#define RC_ROW_LIMIT 144
#endif
#define RC_TITLE 0
#define RC_PLAY_SCENE 1
#define RC_HELP 2
/* Public symbols permit the host fixture to measure completed guest frames. */
rc_player rc_camera;
rc_game rc_world;
unsigned int rc_frames;
unsigned char rc_scene;
/* Keep hit presentation until a completed frame, even if queued simulation
 * commands consume its gameplay timer before composition begins. */
unsigned char rc_hit_pending;
static app_graphics_session_t session;
static unsigned char budget,paused,autopilot,fresh,detail,half_clear;
#define done rc_done
#define walk_speed rc_walk_speed
#define muted rc_muted
static unsigned char cached_health,cached_kills,cached_state;
static unsigned char cached_key,cached_notice,cached_door;
static unsigned char cached_damage,damage_direction;
static const char damage_labels[5][4]={"   ","[^]","[>]","[v]","[<]"};
static unsigned char module_error;
static unsigned char map_x,map_y;
static unsigned char old_height[RC_RAYS];
static unsigned char old_style[RC_RAYS];
static rc_player rendered_camera;
#define column_pixels (rc_engine->column)
/* Screen-space geometry, indexed by actor identity. A zero height is hidden.
 * Cache what is actually visible: subpixel world motion need not dirty VRAM. */
static rc_billboard projected[RC_OBJECTS];
static unsigned char draw_order[RC_OBJECTS],draw_flash,draw_count;
static const unsigned int palette[16]={
    0x000,0x112,0x223,0x334,0x445,0x667,0x99A,0xDDE,
    0x321,0x653,0xA75,0xFC8,0x163,0x256,0x49B,0x8EF
};
static unsigned char checkpoint(void) {
    if(done) return 1;
    rc_clock();if(budget) {--budget;rc_poll();}
    return done;
}
static void text(unsigned char x,unsigned char y,const char* s,unsigned char color) {
    app_bitmap_text_cursor c;
    c.x=x;c.y=y;c.foreground=color;c.background=1;
    app_bitmap_text(&c,(const unsigned char*)s,(unsigned int)strlen(s),checkpoint);
}
static void number(unsigned char x,unsigned char y,unsigned char value) {
    /* HUD health/kills are at most 100; bounded subtraction avoids three
     * promoted divisions and their C argument adapters on every HUD change. */
    char s[4];s[0]=s[1]='0';
    if(value>=100) {value-=100;s[0]='1';}
    while(value>=10) {value-=10;++s[1];}
    s[2]=(char)('0'+value);s[3]=0;
    text(x,y,s,15);
}
static void settings(void) {
    char s[2];s[0]=(char)('0'+walk_speed);s[1]=0;
    text(8,2,s,15);text(25,2,detail==1?"80 ":detail==2?"40R":"40 ",15);
    s[0]=(char)('0'+rc_turn_speed);text(19,2,s,15);
}
static void hud(void) {
    /* Snapshot volatile bytes: installed Z80 codegen otherwise passes the
     * comparison subtraction (kills-cached_kills) as the number argument.
     * Guest checks compare the actual HUD glyphs with the model values. */
    volatile unsigned char health=rc_world.health,kills=rc_world.kills;
    volatile unsigned char key=rc_world.key;
    unsigned char state=rc_world.state?rc_world.state:!key?4:!rc_world.door_open?5:rc_world.kills<RC_ENEMIES?6:3;
    unsigned char notice=rc_world.hurt?5:rc_world.notice?rc_world.message:0;
    unsigned char damage=rc_world.hurt?damage_direction+1:0;
    if(cached_health!=health) {number(9,24,health);cached_health=health;}
    if(cached_kills!=kills) {number(25,24,kills);cached_kills=kills;}
    if(cached_key!=key) {text(10,25,key?"OK":"--",14);cached_key=key;}
    if(cached_notice!=notice) {
        text(2,3,rc_engine->message(notice==5?1:notice?notice+1:0),notice==5?10:14);
        cached_notice=notice;
    }
    if(cached_state!=state) {
        text(2,28,rc_engine->message(state>=4?state+4:state==3?11:state+5),rc_world.state==RC_LOST?10:14);
        cached_state=state;
    }
    if(cached_damage!=damage) {text(26,3,damage_labels[damage],10);cached_damage=damage;}
}
static void map_cell(unsigned char x,unsigned char y,unsigned char player) {
    unsigned char material=rc_map[(unsigned int)y*16+x];
    unsigned char color=player?15:material==4?11:material==5?14:material?5:1;
    unsigned char i;
    if(!player && !material) for(i=0;i<RC_ITEMS;++i)
        if(!(rc_world.pickups&(1<<i)) && (rc_items[i].x>>8)==x && (rc_items[i].y>>8)==y)
            color=rc_items[i].kind==RC_KEY?14:12;
    app_bitmap_rect(256u+(unsigned int)x*4,176u+(unsigned int)y*4,4,4,color,0);
}
static void minimap(unsigned char reset) {
    unsigned char x=(unsigned char)(rc_camera.x>>8),y=(unsigned char)(rc_camera.y>>8),a,b;
    if(reset) for(b=0;b<16;++b) {for(a=0;a<16;++a) map_cell(a,b,0);rc_clock();}
    else if(x==map_x && y==map_y) return;
    else map_cell(map_x,map_y,0);
    map_cell(x,y,1);map_x=x;map_y=y;
}
static void invalidate(const rc_billboard* p) {
    unsigned char c;
    if(!p->height) return;
    for(c=p->left;c<=p->right;++c) old_height[c]=0;
}
/* Project once, then invalidate only old/new actor bounds when their visible
 * geometry changes. Camera motion also changes wall occlusion and ordering. */
void rc_prepare_foreground(unsigned char moved) {
    int16_t depth,side,center,left,right,x,y;
    unsigned int full,height;
    unsigned char i,j,tmp,bottom,visible,kind;
#ifdef RC_ACTOR_SHAPES
    unsigned char body;
#endif
    rc_billboard* p;
    rc_billboard old;
    draw_count=0;
    for(i=0;i<RC_OBJECTS;++i) {
        p=&projected[i];old=*p;
#ifdef RC_ACTOR_LIVE
        /* Height alone owns visibility. Every visible field is assigned
         * below; hidden records retain stable, unused geometry so old/new
         * comparisons and invalidation still detect each transition once. */
        p->height=0;
#else
        memset(p,0,sizeof *p);
#endif
        kind=0;
        if(i<RC_ENEMIES) {visible=rc_world.enemies[i].health;x=rc_world.enemies[i].x;y=rc_world.enemies[i].y;}
        else {j=i-RC_ENEMIES;visible=(unsigned char)!(rc_world.pickups&(1<<j));x=rc_items[j].x;y=rc_items[j].y;kind=rc_items[j].kind;}
        if(visible) {
            rc_project(&rc_camera,x,y,&depth,&side);
            if(depth>=64) {
                center=40+rc_ratio64(side,(unsigned int)depth);
                full=rc_reciprocal((unsigned int)depth);height=kind?full/3:full*3/4;
                if(height>(kind?48:112)) height=kind?48:112;
#ifdef RC_ACTOR_SHAPES
                body=rc_actor_body[height];
                /* floor(floor(h/3)/4) == floor(h/12). Height is <=112. */
                left=center-(int16_t)(body>>2)-1;right=center+(int16_t)(body>>2)+1;
#else
                left=center-(int16_t)(height/12)-1;right=center+(int16_t)(height/12)+1;
#endif
                if(height>=4 && right>=0 && left<RC_RAYS) {
                    if(left<0) left=0;if(right>=RC_RAYS) right=RC_RAYS-1;
                    bottom=(unsigned char)(VIEW_Y+VIEW_H/2+(full>VIEW_H?VIEW_H:full)/2);
                    p->depth=depth;p->center=center;p->left=(unsigned char)left;p->right=(unsigned char)right;
                    p->height=(unsigned char)height;p->top=(unsigned char)(bottom-height-VIEW_Y);
                    p->head=(unsigned char)(height/4);
#ifdef RC_ACTOR_SHAPES
                    p->body=body;
#ifdef RC_ACTOR_PACK
                    p->chest=(unsigned char)(body+(body>>2)+((rc_actor_delta[height>>3]>>(height&7))&1));
#else
                    p->chest=rc_actor_chest[height];
#endif
#else
                    p->body=(unsigned char)(height/3);p->chest=(unsigned char)(height*5/12);
#endif
                    p->feet=(unsigned char)(p->top+height*3/4);p->kind=kind;
                    p->ink=kind?(kind==RC_KEY?0xEE:0xCC):((rc_hit_pending || rc_world.hit_flash) && rc_world.hit_target==i?0xFF:0xEE);
                }
            }
        }
        if(moved || memcmp(p,&old,sizeof *p)) {invalidate(&old);invalidate(p);}
        if(p->height) draw_order[draw_count++]=i;
        /* Projection can span a video deadline even before column drawing. */
        rc_clock();
    }
#ifdef RC_FOREGROUND_COVERAGE
    rc_coverage_build(projected);
#endif
    for(i=0;i<draw_count;++i) for(j=i+1;j<draw_count;++j)
        if(projected[draw_order[i]].depth<projected[draw_order[j]].depth) {
            tmp=draw_order[i];draw_order[i]=draw_order[j];draw_order[j]=tmp;
        }
    /* A flash is on/off visually, even though its simulation counter changes. */
    if(draw_flash!=(unsigned char)(rc_world.flash!=0)) for(i=37;i<=42;++i) old_height[i]=0;
    draw_flash=(unsigned char)(rc_world.flash!=0);
}
static void render(void) {
    rc_hit h;
    rc_wall wall;
    rc_foreground_work fg;
    unsigned int height;
    unsigned char index,color,texture,moved,style;
#ifdef RC_RENDER_STATIC_COLUMN
    /* The renderer is nonreentrant; checkpoints only queue input. A static
     * byte avoids repeated indexed stack loads and is assigned before use. */
    static unsigned char col;
#else
    unsigned char col;
#endif
#ifdef RC_WALL_PAIR
    unsigned char wall_pair;
#endif
    if(half_clear) {app_bitmap_rect(0,VIEW_Y,320,VIEW_H,1,checkpoint);half_clear=0;}
    moved=(unsigned char)(fresh || rendered_camera.x!=rc_camera.x || rendered_camera.y!=rc_camera.y || rendered_camera.angle!=rc_camera.angle);
#ifdef RC_WALL_PAIR
    /* 254 disables reuse for this entire frame; live tags are odd 1..79 or
     * 255 (invalid). Hoist motion/mode tests out of every column. */
    wall_pair=(moved && detail!=1)?255:254;
#endif
    rc_prepare_foreground(moved);
    fg.pixels=column_pixels;fg.actors=projected;fg.order=draw_order;fg.count=draw_count;fg.flash=draw_flash;
    rc_columns_begin();
#ifdef RC_FRAME_RAYS
    rc_ray_begin(&rc_camera);
#endif
    for(index=0;index<RC_RAYS && !done;++index) {
        col=rc_render_column(index);
        budget=(unsigned char)!(col&1);checkpoint();
        if(!moved && old_height[col]) continue;
            if(detail==1 || !(col&1) || !moved) {
#ifdef RC_FRAME_RAYS
                rc_ray_ready(&rc_camera,(unsigned char)(detail==1?col:(col|1)),&h);
#else
                rc_ray(&rc_camera,(unsigned char)(detail==1?col:(col|1)),&h);
#endif
                fg.depth=h.distance;
#ifdef RC_WALL_HEIGHT
                height=rc_wall_height(h.distance);
#else
                height=rc_reciprocal(h.distance);
                if(height>VIEW_H) height=VIEW_H;
                if(height<2) height=2;
#endif
                color=(unsigned char)RC_WALL_MATERIAL_COLOR(h.material);
                if(h.side) --color;
                if(h.distance>1536 && color>2) --color;
#ifdef RC_WALL_STYLE_KEY
                texture=RC_WALL_TEXTURE_KEY(h.texture);
#else
                texture=h.texture;
#endif
            } else {height=old_height[col-1];color=old_style[col-1]>>4;texture=old_style[col-1]&15;}
        style=(unsigned char)((color<<4)|texture);
        if(!fresh && height==old_height[col] && style==old_style[col]) continue;
        wall.height=(unsigned char)height;wall.color=color;wall.texture=texture;wall.pixels=column_pixels;
#ifdef RC_WALL_PAIR
        /* A reduced-detail odd column uses exactly its preceding even ray.
         * Reuse RAM only when that even column was actually painted and its
         * foreground is empty or wholly overwritten by the odd compositor.
         * Checkpoints queue input, never draw or mutate
         * the camera/buffer. This frame-local tag cannot survive a mode change,
         * skipped even column, removed actor or a different render invocation. */
        if(wall_pair!=col)
#endif
        rc_wall_build(&wall);
        fg.column=col;rc_foreground_build(&fg);
#ifdef RC_WALL_PAIR
        if(wall_pair!=254)
#ifdef RC_WALL_PAIR_LEAF
            wall_pair=rc_wall_pair_tag(col);
#else
            wall_pair=(!(col&1) && (col<RC_PAIR_BLOCK_FIRST || col>44) && !rc_actor_columns[col])?(unsigned char)(col+1):255;
#endif
#endif
        /* One address setup per byte stripe replaces the previous 20+ span
         * setups per textured ray. DATA0 retains its stride-160 increment. */
#ifdef RC_COLUMN_ROWS
#if RC_ROW_LIMIT < 144
        if(height<=RC_ROW_LIMIT && old_height[col]<=RC_ROW_LIMIT && !fresh && old_height[col]) {
#else
        if(!fresh && old_height[col]) {
#endif
            /* Actor/flash invalidation zeros old_height. Only untouched
             * columns may keep the identical sky/floor outside both wall
             * bands. Static gun/aim pixels there also remain identical. */
            unsigned char extent=(unsigned char)(height>old_height[col]?height:old_height[col]);
            rc_column_write_rows(column_pixels,col,(144-extent)>>1,extent);
        } else rc_column_write(column_pixels,col);
#else
        rc_column_write(column_pixels,col);
#endif
        old_height[col]=height;old_style[col]=style;
    }
    rendered_camera=rc_camera;
    fresh=rc_hit_pending=0;++rc_frames;
}
#ifndef RC_BOARD_BENCH
static void show_scene(unsigned char scene,unsigned char clear,unsigned char new_game) {
    rc_scene=scene;rc_hit_pending=0;rc_timing_active=0;rc_timing_reset();rc_audio_stop();budget=255;
    if(clear && !app_bitmap_clear(1,checkpoint)) return;
    if(!rc_menu_draw(scene,muted,text)) {module_error=done=1;return;}
    settings();
    if(scene==RC_PLAY_SCENE) {
        if(!rc_engine_load()) {module_error=done=1;return;}
        if(new_game) rc_game_new(&rc_world,&rc_camera);else rc_engine->restore(&rc_world);
        cached_health=cached_kills=cached_state=cached_key=cached_notice=cached_damage=255;cached_door=rc_world.door_open;
        budget=0;hud();minimap(1);fresh=1;render();
        if(paused) text(14,1,"PAUSED",11);
    }
    budget=0;rc_timing_discard();rc_timing_active=(unsigned char)(scene==RC_PLAY_SCENE && !paused && !rc_world.state);
}
#endif
#ifdef RC_BOARD_BENCH
#include "board_bench.inc"
#else
void transient_main(void) {
    unsigned char i,actions,flags,dirty=0,event,steps,back=RC_TITLE,old_pickups;
    rc_command command;
    rc_controls_init();rc_audio_init();paused=autopilot=rc_column_half=half_clear=0;fresh=1;rc_frames=0;budget=255;detail=1;
    app_puts("RAYCAST: native\n");
    if(!app_graphics_capture(&session,APP_GRAPHICS_OWN_PSG)) return;
    rc_columns_capture();
    if(!app_bitmap_clear(1,checkpoint)) goto cleanup;
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR,0x10);
    for(i=0;i<16;++i) {
        app_platform_vera_write_reg(3,(unsigned char)palette[i]);
        app_platform_vera_write_reg(3,(unsigned char)(palette[i]>>8));
    }
    app_vera_set_bitmap_mode(0x10000UL);show_scene(RC_TITLE,0,0);
    while(!done) {
        actions=rc_menu_actions;rc_menu_actions=0;flags=(unsigned char)rc_extra;rc_extra=0;budget=0;
        if(actions&APP_ACTION_QUIT) break;
        if(flags&1) {muted=(unsigned char)!muted;rc_audio_stop();text(31,1,muted?"OFF":"ON ",7);}
        if(flags&8 && walk_speed>1) --walk_speed;
        if(flags&16 && walk_speed<3) ++walk_speed;
        if(flags&128) {rc_turn_speed=rc_turn_speed==3?1:rc_turn_speed+1;settings();}
        else if(flags&24) settings();
        if(flags&32) {detail=detail==2?1:detail==1?0:2;half_clear=rc_column_half=(unsigned char)(detail==2);fresh=dirty=1;settings();}
        if(flags&4) autopilot=(unsigned char)!autopilot;
        if(flags&2) {paused=autopilot=0;rc_lost=0;show_scene(RC_PLAY_SCENE,1,1);dirty=0;}
        else if(flags&64) {back=rc_scene==RC_HELP?back:rc_scene;show_scene(rc_scene==RC_HELP?back:RC_HELP,1,0);dirty=0;}
        else if(rc_scene!=RC_PLAY_SCENE && (actions&APP_ACTION_CONFIRM)) {
            if(rc_scene==RC_TITLE) {paused=0;show_scene(RC_PLAY_SCENE,1,1);}
            else show_scene(back,1,0);
            dirty=0;
        }
        else if(rc_scene==RC_PLAY_SCENE && !rc_world.state && (actions&APP_ACTION_PAUSE)) {
            paused=(unsigned char)!paused;rc_timing_reset();rc_audio_stop();text(14,1,paused?"PAUSED":"      ",11);
        }
        if(rc_lost) {rc_lost=0;paused=1;rc_timing_reset();rc_audio_stop();if(rc_scene==RC_PLAY_SCENE) text(14,1,"PAUSED",11);}
        rc_timing_active=(unsigned char)(rc_scene==RC_PLAY_SCENE && !paused && !rc_world.state);
        if(rc_timing_active) {
            steps=0;
            while(steps<8 && rc_command_next(&command)) {
                ++steps;rc_camera.angle=(unsigned char)((rc_camera.angle+(autopilot?1:command.turn))&127);
                rc_walk(&rc_camera,command.forward,command.strafe,command.speed);
                old_pickups=rc_world.pickups;
                event=rc_game_tick(&rc_world,&rc_camera,command.fire,command.use);
                if(event&2) rc_hit_pending=1;
                if(event&4) damage_direction=rc_damage_direction(&rc_camera,&rc_world.enemies[rc_world.attacker]);
                rc_audio_event(event,rc_world.state);hud();minimap(0);
                if(old_pickups!=rc_world.pickups) for(i=0;i<RC_ITEMS;++i)
                    if((old_pickups^rc_world.pickups)&(1<<i)) map_cell((unsigned char)(rc_items[i].x>>8),(unsigned char)(rc_items[i].y>>8),0);
                if(old_pickups!=rc_world.pickups) map_cell((unsigned char)(rc_camera.x>>8),(unsigned char)(rc_camera.y>>8),1);
                if(cached_door!=rc_world.door_open) {cached_door=rc_world.door_open;map_cell(RC_DOOR_X,RC_DOOR_Y,0);fresh=1;}
                dirty=1;budget=1;checkpoint();budget=0;
                if(rc_world.state) {rc_timing_active=0;rc_timing_discard();break;}
                if(done || rc_lost || (rc_menu_actions&(APP_ACTION_PAUSE|APP_ACTION_QUIT)) || rc_extra) break;
            }
        }
        if(done || rc_lost || (rc_menu_actions&(APP_ACTION_PAUSE|APP_ACTION_QUIT)) || rc_extra) continue;
        if(rc_scene==RC_PLAY_SCENE && dirty && !paused) {render();dirty=0;}
        if(!rc_wait_video()) {done=1;break;}
    }
cleanup:
    rc_timing_active=0;rc_audio_stop();rc_columns_restore();app_graphics_restore(&session);
    if(module_error) app_puts("RAYCAST: install matching game modules\n");
    app_puts("RAYCAST exit\n");
}
#endif
