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
#ifndef RC_BENCH2
static unsigned char cached_health,cached_kills,cached_state;
static unsigned char cached_key,cached_notice;
static unsigned char cached_damage,damage_direction;
static const char damage_labels[5][4]={"   ","[^]","[>]","[v]","[<]"};
static unsigned char module_error;
static unsigned char map_x,map_y;
#endif
static unsigned char old_height[RC_RAYS];
static unsigned char old_style[RC_RAYS];
static rc_player rendered_camera;
#define column_pixels (rc_engine->column)
/* Screen-space geometry, indexed by actor identity. A zero height is hidden.
 * Cache what is actually visible: subpixel world motion need not dirty VRAM. */
static rc_billboard projected[RC_OBJECTS];
static unsigned char draw_order[RC_OBJECTS],draw_flash,draw_count;
/* Projection, composition, HUD/text and minimap never nest. Checkpoints only
 * sample input/time. Keep simultaneous caller/callee values together, such
 * as digits/cursor and minimap/map_cell. No scratch pointer escapes a call.
 * The moved flag stays outside: it remains live across projection. */
#ifdef _6502
static union {
    struct {
        int16_t depth,side,center,left,right,x,y;
        unsigned int full,height;
        unsigned char i,j,tmp,bottom,visible,kind;
#ifdef RC_ACTOR_SHAPES
        unsigned char body;
#endif
        rc_billboard* p;
        rc_billboard old;
    } prep;
    struct {
        rc_hit h;
        rc_wall wall;
        rc_foreground_work fg;
#ifdef RC_WALL_HEIGHT
        unsigned char height;
#else
        unsigned int height;
#endif
        unsigned char index,color,texture,style,col;
#if defined(RC_WALL_CACHE) && !defined(RC_WALL_CACHE_LEAF)
        unsigned char cached_height,cached_style,wall_clean;
#endif
#ifdef RC_WALL_PAIR
        unsigned char wall_pair;
#endif
    } draw;
    struct {
        char digits[4];
        app_bitmap_text_cursor cursor;
        volatile unsigned char health,kills,key;
        unsigned char state,notice,damage;
    } text;
    struct {unsigned char x,y,a,b,material,color,i;} map;
} scratch;
#define PREP(field) scratch.prep.field
#define DRAW(field) scratch.draw.field
#define TEXT(field) scratch.text.field
#define MAP(field) scratch.map.field
#else
/* zsdcc emits smaller code for its ordinary locals. */
#define PREP(field) field
#define DRAW(field) field
#define TEXT(field) field
#define MAP(field) field
#endif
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
#ifndef _6502
    app_bitmap_text_cursor cursor;
#endif
    TEXT(cursor).x=x;TEXT(cursor).y=y;TEXT(cursor).foreground=color;TEXT(cursor).background=1;
    app_bitmap_text(&TEXT(cursor),(const unsigned char*)s,(unsigned int)strlen(s),checkpoint);
}
#if defined(RC_BENCH2) || defined(RC_GAME_TILES)
#define RC_TILES
#include "tile_bench.inc"
#endif
#ifdef RC_BENCH2
static void number(unsigned char x,unsigned char y,unsigned int value)
#else
static void number(unsigned char x,unsigned char y,unsigned char value)
#endif
{
#ifndef _6502
    char digits[4];
#endif
    /* Bounded subtraction avoids three promoted divisions per label. */
    TEXT(digits)[0]=TEXT(digits)[1]='0';
#ifdef RC_BENCH2
    while(value>=100) {value-=100;++TEXT(digits)[0];}
#else
    if(value>=100) {value-=100;TEXT(digits)[0]='1';}
#endif
    while(value>=10) {value-=10;++TEXT(digits)[1];}
    TEXT(digits)[2]=(char)('0'+value);TEXT(digits)[3]=0;
    text(x,y,TEXT(digits),15);
}
#ifndef RC_BENCH2
static void settings(void) {
#ifndef _6502
    char digits[2];
#endif
    TEXT(digits)[0]=(char)('0'+walk_speed);TEXT(digits)[1]=0;
    text(8,2,TEXT(digits),15);text(25,2,detail==1?"80 ":detail==2?"40R":detail==3?"40T":"40 ",15);
    TEXT(digits)[0]=(char)('0'+rc_turn_speed);text(19,2,TEXT(digits),15);
}
static void hud(void) {
#ifndef _6502
    volatile unsigned char health,kills,key;
    unsigned char state,notice,damage;
#endif
    /* Snapshot volatile bytes: installed Z80 codegen otherwise passes the
     * comparison subtraction (kills-cached_kills) as the number argument.
     * Guest checks compare the actual HUD glyphs with the model values. */
    TEXT(health)=rc_world.health;TEXT(kills)=rc_world.kills;
    TEXT(key)=rc_world.key;
    TEXT(state)=rc_world.state;
    if(!TEXT(state)) TEXT(state)=!TEXT(key)?4:!rc_world.door_open?5:rc_world.kills<RC_ENEMIES?6:3;
    TEXT(notice)=rc_world.hurt?5:rc_world.notice?rc_world.message:0;
    TEXT(damage)=rc_world.hurt?damage_direction+1:0;
    if(cached_health!=TEXT(health)) {number(9,24,TEXT(health));cached_health=TEXT(health);}
    if(cached_kills!=TEXT(kills)) {number(25,24,TEXT(kills));cached_kills=TEXT(kills);}
    if(cached_key!=TEXT(key)) {text(10,25,TEXT(key)?"OK":"--",14);cached_key=TEXT(key);}
    if(cached_notice!=TEXT(notice)) {
        text(2,3,rc_engine->message(TEXT(notice)),TEXT(notice)==5?10:14);
        cached_notice=TEXT(notice);
    }
    if(cached_state!=TEXT(state)) {
        text(2,27,rc_engine->message(TEXT(state)+5),rc_world.state==RC_LOST?10:14);
        cached_state=TEXT(state);
    }
    if(cached_damage!=TEXT(damage)) {text(26,3,damage_labels[TEXT(damage)],10);cached_damage=TEXT(damage);}
}
static void map_cell(unsigned char x,unsigned char y,unsigned char player) {
#ifndef _6502
    unsigned char material,color,i;
#endif
    MAP(material)=rc_map[(unsigned int)y*16+x];
    MAP(color)=player?15:MAP(material)==4?11:MAP(material)==5?14:MAP(material)?5:1;
    if(!player && !MAP(material)) for(MAP(i)=0;MAP(i)<RC_ITEMS;++MAP(i))
        if(!(rc_world.pickups&(1<<MAP(i))) && (rc_items[MAP(i)].x>>8)==x && (rc_items[MAP(i)].y>>8)==y)
            MAP(color)=rc_items[MAP(i)].kind==RC_KEY?14:12;
    app_bitmap_rect(256u+(unsigned int)x*4,176u+(unsigned int)y*4,4,4,MAP(color),0);
}
static void minimap(unsigned char reset) {
#ifndef _6502
    unsigned char x,y,a,b;
#endif
    MAP(x)=(unsigned char)(rc_camera.x>>8);MAP(y)=(unsigned char)(rc_camera.y>>8);
    if(reset) for(MAP(b)=0;MAP(b)<16;++MAP(b)) {for(MAP(a)=0;MAP(a)<16;++MAP(a)) map_cell(MAP(a),MAP(b),0);rc_clock();}
    else if(MAP(x)==map_x && MAP(y)==map_y) return;
    else map_cell(map_x,map_y,0);
    map_cell(MAP(x),MAP(y),1);map_x=MAP(x);map_y=MAP(y);
}
#endif
static void invalidate(const rc_billboard* p) {
    unsigned char c;
    if(!p->height) return;
    for(c=p->left;c<=p->right;++c) {
        old_height[c]=0;
#ifdef RC_TILES
        if(tile_mode) old_height[c^1]=0;
#endif
    }
}
/* Project once, then invalidate only old/new actor bounds when their visible
 * geometry changes. Camera motion also changes wall occlusion and ordering. */
void rc_prepare_foreground(unsigned char moved) {
#ifndef _6502
    int16_t depth,side,center,left,right,x,y;
    unsigned int full,height;
    unsigned char i,j,tmp,bottom,visible,kind;
#ifdef RC_ACTOR_SHAPES
    unsigned char body;
#endif
    rc_billboard* p;
    rc_billboard old;
#endif
    draw_count=0;
    for(PREP(i)=0;PREP(i)<RC_OBJECTS;++PREP(i)) {
        PREP(p)=&projected[PREP(i)];PREP(old)=*PREP(p);
#ifdef RC_ACTOR_LIVE
        /* Height alone owns visibility. Every visible field is assigned
         * below; hidden records retain stable, unused geometry so old/new
         * comparisons and invalidation still detect each transition once. */
        PREP(p)->height=0;
#else
        memset(PREP(p),0,sizeof *PREP(p));
#endif
        PREP(kind)=0;
        if(PREP(i)<RC_ENEMIES) {PREP(visible)=rc_world.enemies[PREP(i)].health;PREP(x)=rc_world.enemies[PREP(i)].x;PREP(y)=rc_world.enemies[PREP(i)].y;}
        else {PREP(j)=PREP(i)-RC_ENEMIES;PREP(visible)=(unsigned char)!(rc_world.pickups&(1<<PREP(j)));PREP(x)=rc_items[PREP(j)].x;PREP(y)=rc_items[PREP(j)].y;PREP(kind)=rc_items[PREP(j)].kind;}
        if(PREP(visible)) {
            rc_project(&rc_camera,PREP(x),PREP(y),&PREP(depth),&PREP(side));
            if(PREP(depth)>=64) {
                PREP(center)=40+rc_ratio64(PREP(side),(unsigned int)PREP(depth));
                PREP(full)=rc_reciprocal((unsigned int)PREP(depth));PREP(height)=PREP(kind)?PREP(full)/3:PREP(full)*3/4;
                if(PREP(height)>(PREP(kind)?48:112)) PREP(height)=PREP(kind)?48:112;
#ifdef RC_ACTOR_SHAPES
                PREP(body)=rc_actor_body[PREP(height)];
                /* floor(floor(h/3)/4) == floor(h/12). Height is <=112. */
                PREP(left)=PREP(center)-(int16_t)(PREP(body)>>2)-1;PREP(right)=PREP(center)+(int16_t)(PREP(body)>>2)+1;
#else
                PREP(left)=PREP(center)-(int16_t)(PREP(height)/12)-1;PREP(right)=PREP(center)+(int16_t)(PREP(height)/12)+1;
#endif
                if(PREP(height)>=4 && PREP(right)>=0 && PREP(left)<RC_RAYS) {
                    if(PREP(left)<0) PREP(left)=0;if(PREP(right)>=RC_RAYS) PREP(right)=RC_RAYS-1;
                    PREP(bottom)=(unsigned char)(VIEW_Y+VIEW_H/2+(PREP(full)>VIEW_H?VIEW_H:PREP(full))/2);
                    PREP(p)->depth=PREP(depth);PREP(p)->center=PREP(center);PREP(p)->left=(unsigned char)PREP(left);PREP(p)->right=(unsigned char)PREP(right);
                    PREP(p)->height=(unsigned char)PREP(height);PREP(p)->top=(unsigned char)(PREP(bottom)-PREP(height)-VIEW_Y);
                    PREP(p)->head=(unsigned char)(PREP(height)/4);
#ifdef RC_ACTOR_SHAPES
                    PREP(p)->body=PREP(body);
#ifdef RC_ACTOR_PACK
                    PREP(p)->chest=(unsigned char)(PREP(body)+(PREP(body)>>2)+((rc_actor_delta[PREP(height)>>3]>>(PREP(height)&7))&1));
#else
                    PREP(p)->chest=rc_actor_chest[PREP(height)];
#endif
#else
                    PREP(p)->body=(unsigned char)(PREP(height)/3);PREP(p)->chest=(unsigned char)(PREP(height)*5/12);
#endif
                    PREP(p)->feet=(unsigned char)(PREP(p)->top+PREP(height)*3/4);PREP(p)->kind=PREP(kind);
                    PREP(p)->ink=PREP(kind)?(PREP(kind)==RC_KEY?0xEE:0xCC):((rc_hit_pending || rc_world.hit_flash) && rc_world.hit_target==PREP(i)?0xFF:0xEE);
                }
            }
        }
        if(moved || memcmp(PREP(p),&PREP(old),sizeof *PREP(p))) {invalidate(&PREP(old));invalidate(PREP(p));}
        if(PREP(p)->height) draw_order[draw_count++]=PREP(i);
        /* Projection can span a video deadline even before column drawing. */
        rc_clock();
    }
#ifdef RC_FOREGROUND_COVERAGE
    rc_coverage_build(projected);
#endif
    for(PREP(i)=0;PREP(i)<draw_count;++PREP(i)) for(PREP(j)=PREP(i)+1;PREP(j)<draw_count;++PREP(j))
        if(projected[draw_order[PREP(i)]].depth<projected[draw_order[PREP(j)]].depth) {
            PREP(tmp)=draw_order[PREP(i)];draw_order[PREP(i)]=draw_order[PREP(j)];draw_order[PREP(j)]=PREP(tmp);
        }
    /* A flash is on/off visually, even though its simulation counter changes. */
    if(draw_flash!=(unsigned char)(rc_world.flash!=0)) for(PREP(i)=37;PREP(i)<=42;++PREP(i)) old_height[PREP(i)]=0;
    draw_flash=(unsigned char)(rc_world.flash!=0);
}
#ifdef RC_WALL_PLANS
/* Material, side and fog are resolved once per hit. Keep the low
 * nibble for the existing texture key and leave HUD colours intact. */
unsigned char rc_wall_plan;
static const unsigned char wall_ink[6][4]={
    {7,6,5,4},{7,6,5,4},{11,10,9,8},{14,13,12,12},{11,10,9,8},{15,14,13,12}
};
#endif
static void render(void) {
#ifndef _6502
#if defined(RC_WALL_CACHE) && !defined(RC_WALL_CACHE_LEAF)
    /* Nonreentrant frame metadata: avoid indexed stack loads on Z80. */
    static unsigned char cached_height,cached_style,wall_clean;
#endif
    rc_hit h;
    rc_wall wall;
    rc_foreground_work fg;
#ifdef RC_WALL_HEIGHT
    unsigned char height;
#else
    unsigned int height;
#endif
    unsigned char index,color,texture,style;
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
#endif
    unsigned char moved;
#ifdef RC_GAME_TILES
    if(fresh && (detail==3 ? !tile_mode : tile_mode)) {
        tile_mode=detail==3?1:0;
        tile_setup();
    }
#endif
    if(half_clear) {app_bitmap_rect(0,VIEW_Y,320,VIEW_H,1,checkpoint);half_clear=0;}
#if defined(RC_WALL_PLANS) && !defined(RC_BOARD_BENCH)
    rc_wall_plan=(unsigned char)(detail==0 || detail==2);
#endif
    moved=(unsigned char)(fresh || rendered_camera.x!=rc_camera.x || rendered_camera.y!=rc_camera.y || rendered_camera.angle!=rc_camera.angle);
    rc_prepare_foreground(moved);
#ifdef RC_WALL_CACHE_LEAF
    rc_wall_cache_key[0]=0;
#endif
#if defined(RC_WALL_CACHE) && !defined(RC_WALL_CACHE_LEAF)
    DRAW(wall_clean)=0;
#endif
#ifdef RC_WALL_PAIR
    /* 254 disables reuse for this entire frame; live tags are odd 1..79 or
     * 255 (invalid). Hoist motion/mode tests out of every column. */
    DRAW(wall_pair)=(moved && detail!=1)?255:254;
#endif
    DRAW(fg).pixels=column_pixels;DRAW(fg).actors=projected;DRAW(fg).order=draw_order;DRAW(fg).count=draw_count;DRAW(fg).flash=draw_flash;
    rc_columns_begin();
#ifdef RC_FRAME_RAYS
    rc_ray_begin(&rc_camera);
#endif
    for(DRAW(index)=0;DRAW(index)<RC_RAYS && !done;++DRAW(index)) {
        DRAW(col)=rc_render_column(DRAW(index));
        budget=(unsigned char)!(DRAW(col)&1);checkpoint();
#ifdef RC_BENCH2
        if(tile_mode==2 && (DRAW(col)<20 || DRAW(col)>=60)) continue;
#endif
#ifdef RC_TILES
        if(tile_mode==1 && (DRAW(col)&1) && tile_pair) continue;
#endif
        if(!moved && old_height[DRAW(col)]) continue;
            if(detail==1 || !(DRAW(col)&1) || !moved) {
#ifdef RC_FRAME_RAYS
                rc_ray_ready(&rc_camera,(unsigned char)(detail==1?DRAW(col):(DRAW(col)|1)),&DRAW(h));
#else
                rc_ray(&rc_camera,(unsigned char)(detail==1?DRAW(col):(DRAW(col)|1)),&DRAW(h));
#endif
                DRAW(fg).depth=DRAW(h).distance;
#ifdef RC_WALL_HEIGHT
                DRAW(height)=rc_wall_height(DRAW(h).distance);
#else
                DRAW(height)=rc_reciprocal(DRAW(h).distance);
                if(DRAW(height)>VIEW_H) DRAW(height)=VIEW_H;
                if(DRAW(height)<2) DRAW(height)=2;
#endif
#ifdef RC_WALL_PLANS
                if(rc_wall_plan) {
                    DRAW(color)=wall_ink[DRAW(h).material<6?DRAW(h).material:1][(DRAW(h).side<<1)|(DRAW(h).distance>1536)];
                } else
#endif
                {
                    DRAW(color)=(unsigned char)RC_WALL_MATERIAL_COLOR(DRAW(h).material);
                    if(DRAW(h).side) --DRAW(color);
                    if(DRAW(h).distance>1536 && DRAW(color)>2) --DRAW(color);
                }
#ifdef RC_WALL_STYLE_KEY
                DRAW(texture)=RC_WALL_TEXTURE_KEY(DRAW(h).texture);
#else
                DRAW(texture)=DRAW(h).texture;
#endif
            } else {DRAW(height)=old_height[DRAW(col)-1];DRAW(color)=old_style[DRAW(col)-1]>>4;DRAW(texture)=old_style[DRAW(col)-1]&15;}
        DRAW(style)=(unsigned char)((DRAW(color)<<4)|DRAW(texture));
#ifdef RC_TILES
        if(tile_mode && !(DRAW(col)&1)) {
            tile_pair=(DRAW(col)<34 || DRAW(col)>45) && !rc_actor_columns[DRAW(col)] && !rc_actor_columns[DRAW(col)+1];
            if(!fresh && DRAW(height)==old_height[DRAW(col)] && DRAW(style)==old_style[DRAW(col)] && old_height[DRAW(col)+1]) continue;
        } else
#endif
        if(!fresh && DRAW(height)==old_height[DRAW(col)] && DRAW(style)==old_style[DRAW(col)]) continue;
        DRAW(wall).height=(unsigned char)DRAW(height);DRAW(wall).color=DRAW(color);DRAW(wall).texture=DRAW(texture);DRAW(wall).pixels=column_pixels;
#if defined(RC_WALL_CACHE) && !defined(RC_WALL_CACHE_LEAF)
        /* Reuse only the most recent complete, foreground-free wall image.
         * The canonical style and exact height fully describe its pixels.
         * Reset each frame; skipped columns leave the RAM image untouched. */
        if(!(DRAW(wall_clean) && DRAW(cached_height)==DRAW(wall).height && DRAW(cached_style)==DRAW(style)))
#endif
#ifdef RC_WALL_PAIR
        /* A reduced-detail odd column uses exactly its preceding even ray.
         * Reuse RAM only when that even column was actually painted and its
         * foreground is empty or wholly overwritten by the odd compositor.
         * Checkpoints queue input, never draw or mutate
         * the camera/buffer. This frame-local tag cannot survive a mode change,
         * skipped even column, removed actor or a different render invocation. */
        if(DRAW(wall_pair)!=DRAW(col))
#endif
#ifdef RC_WALL_CACHE_LEAF
        rc_wall_cached_build(&DRAW(wall));
#else
        rc_wall_build(&DRAW(wall));
#endif
#ifdef RC_TILES
        if(tile_mode==1 && !(DRAW(col)&1)) {
            tile_column(DRAW(col));
            if(tile_pair) {
#if defined(RC_WALL_CACHE) && !defined(RC_WALL_CACHE_LEAF)
                /* This wall replaced the previous cached RAM column. */
                DRAW(wall_clean)=0;
#endif
                old_height[DRAW(col)+1]=(unsigned char)DRAW(height);
                old_style[DRAW(col)+1]=DRAW(style);
                goto painted;
            }
        }
#endif
        DRAW(fg).column=DRAW(col);rc_foreground_build(&DRAW(fg));
#if defined(RC_WALL_CACHE) && !defined(RC_WALL_CACHE_LEAF)
        DRAW(cached_height)=DRAW(wall).height;DRAW(cached_style)=DRAW(style);
        DRAW(wall_clean)=(unsigned char)!rc_foreground_written;
#endif
#ifdef RC_WALL_PAIR
        if(DRAW(wall_pair)!=254)
#ifdef RC_WALL_PAIR_LEAF
            DRAW(wall_pair)=rc_wall_pair_tag(DRAW(col));
#else
            DRAW(wall_pair)=(!(DRAW(col)&1) && (DRAW(col)<RC_PAIR_BLOCK_FIRST || DRAW(col)>44) && !rc_actor_columns[DRAW(col)])?(unsigned char)(DRAW(col)+1):255;
#endif
#endif
#ifdef RC_BENCH2
        if(tile_mode==2) {
            /* Untimed comparison: duplicate the same center crop at true scale.
             * The right view uses the tile overlay except for bitmap detail. */
            rc_column_write(column_pixels,DRAW(col)-20);
            if(!(DRAW(col)&1)) tile_column(DRAW(col)+20);
            if(!tile_pair) rc_column_write(column_pixels,DRAW(col)+20);
            goto painted;
        }
#endif
        /* One address setup per byte stripe replaces the previous 20+ span
         * setups per textured ray. DATA0 retains its stride-160 increment. */
#ifdef RC_COLUMN_ROWS
#if RC_ROW_LIMIT < 144
        if(DRAW(height)<=RC_ROW_LIMIT && old_height[DRAW(col)]<=RC_ROW_LIMIT && !fresh && old_height[DRAW(col)]) {
#else
        if(!fresh && old_height[DRAW(col)]) {
#endif
            /* Actor/flash invalidation zeros old_height. Only untouched
             * columns may keep the identical sky/floor outside both wall
             * bands. Static gun/aim pixels there also remain identical. */
            unsigned char extent=(unsigned char)(DRAW(height)>old_height[DRAW(col)]?DRAW(height):old_height[DRAW(col)]);
            rc_column_write_rows(column_pixels,DRAW(col),(144-extent)>>1,extent);
        } else rc_column_write(column_pixels,DRAW(col));
#else
        rc_column_write(column_pixels,DRAW(col));
#endif
#ifdef RC_TILES
painted:
#endif
        old_height[DRAW(col)]=DRAW(height);old_style[DRAW(col)]=DRAW(style);
    }
    rendered_camera=rc_camera;
    fresh=rc_hit_pending=0;++rc_frames;
}
#ifndef RC_BOARD_BENCH
static void show_scene(unsigned char scene,unsigned char clear,unsigned char new_game) {
#ifdef RC_GAME_TILES
    if(tile_mode && scene!=RC_PLAY_SCENE) {tile_mode=0;tile_setup();}
#endif
    rc_scene=scene;rc_hit_pending=0;rc_timing_active=0;rc_timing_reset();rc_audio_stop();budget=255;
    if(clear && !app_bitmap_clear(1,checkpoint)) return;
    if(!rc_menu_draw(scene,muted,text)) {module_error=done=1;return;}
    settings();
    if(scene==RC_PLAY_SCENE) {
        if(!rc_engine_load()) {module_error=done=1;return;}
        if(new_game) rc_game_new(&rc_world,&rc_camera);else rc_engine->restore(&rc_world);
        cached_health=cached_kills=cached_state=cached_key=cached_notice=cached_damage=255;
        budget=0;hud();minimap(1);fresh=1;render();
        if(paused) text(14,1,"PAUSED",11);
    }
    /* The main loop enables sampling after all scene changes. */
    budget=0;rc_timing_discard();
}
#endif
#ifdef RC_BOARD_BENCH
#include "board_bench.inc"
#else
void transient_main(void) {
    unsigned char i,actions,dirty=0,event,steps,back=RC_TITLE,old_pickups;
    unsigned char flags;
    rc_command command;
    /* The transient loader clears BSS on every launch. */
    rc_controls_init();rc_audio_init();
    rc_column_half=0;budget=255;detail=1;
    app_puts("RAYCAST: native\n");
    if(!app_graphics_capture(&session,APP_GRAPHICS_OWN_PSG)) return;
    rc_columns_capture();
#ifdef RC_GAME_TILES
    tile_capture();
#endif
    if(!app_bitmap_clear(1,checkpoint)) goto cleanup;
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR,0x10);
    for(i=0;i<16;++i) {
        app_platform_vera_write_reg(3,(unsigned char)palette[i]);
        app_platform_vera_write_reg(3,(unsigned char)(palette[i]>>8));
    }
    app_vera_set_bitmap_mode(0x10000UL);show_scene(RC_TITLE,0,0);
    while(!done) {
        actions=rc_menu_actions;rc_menu_actions=0;flags=(unsigned char)rc_extra;rc_extra=0;budget=0;
        if(rc_scene==RC_TITLE) flags|=rc_menu->choose(&rc_input,text);
        if(rc_scene!=RC_PLAY_SCENE) rc_begin_frame();
        /* A result-screen X takes priority over coincident settings. Use a
         * direct assignment: zsdcc drops the store for a compound OR here. */
        else if(rc_world.state && (rc_input.pressed[0]&APP_SNES_X)) flags=RC_RESTART;
        if((actions&APP_ACTION_QUIT) || flags==RC_MENU_QUIT) break;
        if(flags&1) {muted=(unsigned char)!muted;rc_audio_stop();text(31,1,muted?"OFF":"ON ",7);}
        if(flags&8 && walk_speed>1) --walk_speed;
        if(flags&16 && walk_speed<3) ++walk_speed;
        if(flags&128) {rc_turn_speed=rc_turn_speed==3?1:rc_turn_speed+1;}
        if(flags&32) {detail=detail==2?3:detail==3?1:detail==1?0:2;half_clear=rc_column_half=(unsigned char)(detail==2);fresh=dirty=1;}
        if(flags&(128|32|16|8)) settings();
        if(flags&4) autopilot=(unsigned char)!autopilot;
        if(rc_scene==RC_HELP && (actions&APP_ACTION_CONFIRM)) flags|=RC_TOGGLE_HELP;
        if(flags&RC_RESTART) {paused=autopilot=0;rc_lost=0;show_scene(RC_PLAY_SCENE,1,1);dirty=0;}
        else if(flags&RC_TOGGLE_HELP) {back=rc_scene==RC_HELP?back:rc_scene;show_scene(rc_scene==RC_HELP?back:RC_HELP,1,0);dirty=0;}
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
                if(old_pickups!=rc_world.pickups) {for(i=0;i<RC_ITEMS;++i)
                    if((old_pickups^rc_world.pickups)&(1<<i)) map_cell((unsigned char)(rc_items[i].x>>8),(unsigned char)(rc_items[i].y>>8),0);
                map_cell((unsigned char)(rc_camera.x>>8),(unsigned char)(rc_camera.y>>8),1);
                }
                /* Door opening already has an exact model event; no shadow state. */
                if(event&128) {map_cell(RC_DOOR_X,RC_DOOR_Y,0);fresh=1;}
                dirty=1;budget=1;checkpoint();budget=0;
                /* Discard the last play edges, but retain held buttons. A door
                 * press must be released before X can advance or retry. */
                if(rc_world.state) {rc_timing_active=0;rc_timing_reset();break;}
                if(done || rc_lost || (rc_menu_actions&(APP_ACTION_PAUSE|APP_ACTION_QUIT)) || rc_extra) break;
            }
        }
        if(done || rc_lost || (rc_menu_actions&(APP_ACTION_PAUSE|APP_ACTION_QUIT)) || rc_extra) continue;
        if(rc_scene==RC_PLAY_SCENE && dirty && !paused) {render();dirty=0;}
        if(!rc_wait_video()) {done=1;break;}
    }
cleanup:
#ifdef RC_GAME_TILES
    tile_restore();
#endif
    rc_timing_active=0;rc_audio_stop();rc_columns_restore();app_graphics_restore(&session);
    if(module_error) app_puts("RAYCAST: install matching game modules\n");
    app_puts("RAYCAST exit\n");
}
#endif
