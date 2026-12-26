#include "render.h"
#include "assets.h"
#include "app_bitmap.h"
#include "app_bitmap_text.h"
#include "app_graphics_session.h"
#include "app_platform_vera.h"
#include <string.h>
#define BR_IMAGE 0x1D000UL
static app_graphics_session_t session;
static unsigned char (*check)(void);
static unsigned char fresh,cached_sensitivity;
static unsigned char pointer_visible,cached_lives,cached_level,cached_muted;
static unsigned int pointer_x,pointer_y,cached_score;
static int cached_ball_x,cached_ball_y,cached_paddle;
static void text(unsigned char x,unsigned char y,const char* s,unsigned char color) {
    app_bitmap_text_cursor c; c.x=x;c.y=y;c.foreground=color;c.background=1;
    app_bitmap_text(&c,(const unsigned char*)s,(unsigned int)strlen(s),check);
}
static void digits(char* result,unsigned int value) {
    static const unsigned int place[4]={10000,1000,100,10};
    unsigned char i;
    /* At most nine subtractions per place, with no division runtime calls. */
    for(i=0;i<4;++i) {
        unsigned int unit=place[i];
        char digit='0';
        while(value>=unit) { value-=unit; ++digit; }
        result[i]=digit;
    }
    result[4]=(char)('0'+value);
    result[5]=0;
}
static void number(unsigned char x,unsigned char y,unsigned int value) {
    char result[6];digits(result,value);text(x,y,result,15);
}
static void number_update(unsigned char x,unsigned char y,unsigned int value,unsigned int old) {
    char now[6],before[6];
    unsigned char i;
    digits(now,value);
    digits(before,old);
    /* Submit adjacent changed digits together, skipping every unchanged cell. */
    for(i=0;i<5;) {
        unsigned char start=i;
        while(i<5 && now[i]!=before[i]) ++i;
        if(i!=start) {
            now[i]=0;
            text((unsigned char)(x+start),y,now+start,15);
        }
        ++i;
    }
}
/* Fixed board spans own both pixels of each packed byte. Set DATA0 to
 * bitmap bank 1, increment one, then advance the row address by 160 bytes. */
#if (BR_BRICK_X | BR_BRICK_W | BR_BRICK_DX) & 1
#error BRICKRUN brick spans require paired pixels
#endif
static void stripe(unsigned int offset,unsigned char bytes,unsigned char rows,unsigned char packed) {
    app_platform_vera_write_reg(5,0);
    app_platform_vera_write_reg(2,0x11);
    while(rows--) {
        if(check()) return;
        app_platform_vera_write_reg(0,(unsigned char)offset);
        app_platform_vera_write_reg(1,(unsigned char)(offset>>8));
        app_platform_vera_fill_span(packed,bytes);
        offset+=160;
    }
}
static void hide(void) {
    unsigned char i; for(i=0;i<4;++i) app_vera_sprite_set_format(app_vera_app_sprite_index(i),BR_IMAGE,0,0,0,0x50);
    pointer_visible=0;
}
static void canvas(void) { hide(); if(!fresh) app_bitmap_clear(1,check); fresh=0;cached_sensitivity=0; }
unsigned char br_view_begin(unsigned char (*checkpoint)(void)) {
    unsigned char i; check=checkpoint;
    if(!app_graphics_capture(&session,APP_GRAPHICS_OWN_PSG|APP_GRAPHICS_FOUR_SPRITES)) return 0;
    if(!app_bitmap_clear(1,check)) return 0;
    app_vera_set_vram_addr(APP_VERA_PALETTE_ADDR,0x10);
    for(i=0;i<16;++i) { app_platform_vera_write_reg(3,(unsigned char)br_palette[i]); app_platform_vera_write_reg(3,(unsigned char)(br_palette[i]>>8)); }
    app_vera_set_vram_addr(BR_IMAGE,0x10); app_vera_write_vram(br_sprites,sizeof br_sprites);
    app_vera_set_bitmap_mode(0x10000UL); fresh=1; return 1;
}
void br_view_end(void) { app_graphics_restore(&session); }
void br_view_pointer(unsigned int x,unsigned int y,unsigned char show) {
    if(show) {
        if(!pointer_visible || x!=pointer_x || y!=pointer_y)
            app_vera_sprite_set_format(0,BR_IMAGE+256,x,y,1,0x50);
        pointer_x=x;pointer_y=y;
    } else if(pointer_visible) app_vera_sprite_set_format(0,BR_IMAGE+256,0,0,0,0x50);
    pointer_visible=show;
}
static void sprites(const br_model* m) {
    unsigned char i;
    app_vera_sprite_set_format(0,BR_IMAGE,m->x/16-7,m->y/16-7,m->mode<BR_WON,0x50);
    for(i=0;i<3;++i) app_vera_sprite_set_format(app_vera_app_sprite_index(i+1),BR_IMAGE+128,m->paddle-BR_PADDLE_HALF+i*16,BR_PADDLE_Y,1,0x50);
    cached_ball_x=m->x;cached_ball_y=m->y;cached_paddle=m->paddle;
}
static void brick(const br_model* m,unsigned char i) {
    unsigned int offset=(BR_BRICK_Y+(i/BR_COLS)*BR_BRICK_DY)*160U+
                        (BR_BRICK_X+(i%BR_COLS)*BR_BRICK_DX)/2;
    unsigned char health=m->bricks[i],color=health>1?(health==3?13:14):(unsigned char)(8+i/BR_COLS);
    if(!health) {
        stripe(offset,BR_BRICK_W/2,BR_BRICK_H,0x11);
        return;
    }
    stripe(offset,BR_BRICK_W/2,1,0xFF);
    stripe(offset+160,BR_BRICK_W/2,BR_BRICK_H-2,(unsigned char)(color*17));
    stripe(offset+(BR_BRICK_H-1)*160,BR_BRICK_W/2,1,0x22);
}
static void hud(const br_model* m,unsigned char muted) {
    text(1,1,"SCORE",14);number(7,1,m->score);
    text(15,1,"LIVES",14);number(21,1,m->lives);
    text(28,1,"LEVEL",14);number(34,1,m->level);
    /* Static instructions avoid repainting text as a ball launches/bounces. */
    text(1,28,"SPACE / CLICK / A: SERVE   P: PAUSE   ",14);
    text(1,29,muted?"M: SOUND OFF   Q: QUIT                ":"M: SOUND ON    Q: QUIT                ",12);
    cached_score=m->score;cached_lives=m->lives;cached_level=m->level;cached_muted=muted;
}
void br_view_board(const br_model* m,unsigned char muted) {
    unsigned char i; canvas();
    /* The cleared canvas supplies background at x=4 and x=315. */
    stripe(24*160+2,1,200,0x13);
    stripe(24*160+3,1,200,0x33);
    stripe(24*160+156,1,200,0x33);
    stripe(24*160+157,1,200,0x31);
    stripe(21*160+4,152,3,0x33);
    for(i=0;i<BR_CELLS;++i) brick(m,i);
    hud(m,muted);sprites(m);
}
void br_view_update(const br_model* m,unsigned char muted) {
    unsigned char i,group,bits;
    /* Most frames have no dirty bricks. Skip empty bytes instead of computing
     * a variable shift and byte index for all forty cells every frame. */
    for(group=0;group<sizeof m->dirty;++group) {
        bits=m->dirty[group];i=(unsigned char)(group*8);
        while(bits) { if(bits&1) brick(m,i);bits>>=1;++i; }
    }
    if(m->score!=cached_score) { number_update(7,1,m->score,cached_score);cached_score=m->score; }
    if(m->lives!=cached_lives) { number_update(21,1,m->lives,cached_lives);cached_lives=m->lives; }
    if(m->level!=cached_level) { number_update(34,1,m->level,cached_level);cached_level=m->level; }
    if(muted!=cached_muted) br_view_mute(BR_GAME,muted);
    if(m->x!=cached_ball_x || m->y!=cached_ball_y) {
        app_vera_sprite_move(0,m->x/16-7,m->y/16-7);
        cached_ball_x=m->x;cached_ball_y=m->y;
    }
    if(m->paddle!=cached_paddle) {
        for(i=0;i<3;++i) app_vera_sprite_move(app_vera_app_sprite_index(i+1),m->paddle-BR_PADDLE_HALF+i*16,BR_PADDLE_Y);
        cached_paddle=m->paddle;
    }
}
void br_view_menu_select(unsigned char old_selection,unsigned char selection) {
    if(old_selection==selection) return;
    text(11,(unsigned char)(11+old_selection*3)," ",14);
    text(11,(unsigned char)(11+selection*3),">",14);
}
void br_view_mute(unsigned char scene,unsigned char muted) {
    if(scene==BR_GAME) { text(10,29,muted?"OFF":"ON ",12);cached_muted=muted; }
    else text(12,28,muted?"M: SOUND OFF":"M: SOUND ON ",12);
}
void br_view_sensitivity(unsigned char value) {
    char digit[2];
    if(value==cached_sensitivity) return;
    if(!cached_sensitivity) text(27,29,"MOUSE  /4",12);
    digit[0]=(char)('0'+value);digit[1]=0;text(33,29,digit,12);
    cached_sensitivity=value;
}
void br_view_menu(unsigned char scene,unsigned char selection,unsigned int best,unsigned char muted) {
    unsigned char i; const char* labels[3]; canvas();
    stripe(32*160+20,120,3,0x77);text(14,5,"BRICK RUN",15);
    if(scene==BR_HELP) {
        text(3,9,"BREAK EVERY BRICK IN FIVE LEVELS",14);
        text(3,11,"A/D OR ARROWS: MOVE   SPACE: SERVE",15);
        text(3,13,"MOUSE: MOVE / LEFT CLICK TO SERVE",15);
        text(3,15,"SNES: D-PAD / A OR B / START PAUSE",15);
        text(3,17,"P: PAUSE  M: MUTE  Q: QUIT MENU",15);
        text(3,19,"RIGHT CLICK: PAUSE / RESUME",15);
        text(3,21,"[ / ]: MOUSE SENSITIVITY (1 TO 4)",15);
        text(3,23,"SPACE / CLICK / A: RETURN",14);return;
    }
    if(scene==BR_TITLE) { labels[0]="PLAY";labels[1]="HELP";labels[2]="QUIT"; }
    else if(scene==BR_PAUSE) { text(16,8,"PAUSED",14);labels[0]="RESUME";labels[1]="RESTART";labels[2]="QUIT"; }
    else if(scene==BR_QUIT) { text(12,8,"QUIT TO SHELL?",14);labels[0]="NO, GO BACK";labels[1]="YES, QUIT";labels[2]=0; }
    else { text(12,8,scene==BR_VICTORY?"FIVE LEVELS CLEARED!":"GAME OVER",14);labels[0]="PLAY AGAIN";labels[1]="TITLE";labels[2]="QUIT"; }
    for(i=0;i<3;++i) if(labels[i]) { text(11,(unsigned char)(11+i*3),selection==i?">":" ",14); text(13,(unsigned char)(11+i*3),labels[i],15); }
    text(9,21,"SESSION BEST",14);number(23,21,best);
    text(3,25,"ARROWS / MOUSE / SNES: SELECT",6);
    text(3,26,"SPACE / CLICK / A: CONFIRM",6);
    text(12,28,muted?"M: SOUND OFF":"M: SOUND ON ",12);
}
