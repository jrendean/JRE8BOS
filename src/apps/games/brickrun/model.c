#include "model.h"
#include "levels.h"
#include <string.h>
static void serve(br_model* m) {
    m->mode=BR_SERVE; m->x=m->paddle*16; m->y=(BR_PADDLE_Y-BR_RADIUS-1)*16; m->dx=m->dy=0;
}
static void board(br_model* m) {
    unsigned char i; m->remaining=0;
    for(i=0;i<BR_CELLS;++i) { m->bricks[i]=br_levels[m->level-1][i]; if(m->bricks[i]) ++m->remaining; }
    memset(m->dirty,255,sizeof m->dirty); serve(m);
}
void br_new(br_model* m) { memset(m,0,sizeof *m); m->paddle=160; m->lives=3; m->level=1; board(m); }
void br_move(br_model* m,int position) {
    m->paddle=(int16_t)(position<32?32:position>288?288:position);
    if(m->mode==BR_SERVE) m->x=m->paddle*16;
}
void br_launch(br_model* m) {
    if(m->mode==BR_SERVE) { m->mode=BR_PLAY; m->dx=(m->level&1)?20:-20; m->dy=-(32+m->level*4); }
}
static unsigned char hit(br_model* m,int oldx,int oldy) {
    int x,y,r0,r1,c0,c1,row,col,left,top; unsigned char at;
    /* Reject in Q4 before dividing: most flight is below the brick band.
     * Walls clamp x/y before this call, so these coordinate shifts are unsigned. */
    if(m->y<(BR_BRICK_Y-BR_RADIUS)*16 || m->y>=(BR_BRICK_Y+(BR_ROWS-1)*BR_BRICK_DY+BR_BRICK_H+BR_RADIUS)*16) return 0;
    x=(unsigned int)m->x>>4;y=(unsigned int)m->y>>4;
    r0=y-BR_RADIUS<BR_BRICK_Y?0:(y-BR_RADIUS-BR_BRICK_Y)/BR_BRICK_DY;
    r1=(y+BR_RADIUS-BR_BRICK_Y)/BR_BRICK_DY; if(r1>=BR_ROWS) r1=BR_ROWS-1;
    c0=(x-BR_RADIUS-BR_BRICK_X)/BR_BRICK_DX; if(c0<0) c0=0;
    c1=(x+BR_RADIUS-BR_BRICK_X)/BR_BRICK_DX; if(c1>=BR_COLS) c1=BR_COLS-1;
    for(row=r0;row<=r1;++row) for(col=c0;col<=c1;++col) {
        at=(unsigned char)(row*BR_COLS+col); if(!m->bricks[at]) continue;
        left=BR_BRICK_X+col*BR_BRICK_DX; top=BR_BRICK_Y+row*BR_BRICK_DY;
        if(x+BR_RADIUS<left || x-BR_RADIUS>=left+BR_BRICK_W || y+BR_RADIUS<top || y-BR_RADIUS>=top+BR_BRICK_H) continue;
        if(oldx/16+BR_RADIUS<=left) { m->dx=-m->dx; m->x=(int16_t)((left-BR_RADIUS-1)*16); }
        else if(oldx/16-BR_RADIUS>=left+BR_BRICK_W) { m->dx=-m->dx; m->x=(int16_t)((left+BR_BRICK_W+BR_RADIUS)*16); }
        else if(oldy/16+BR_RADIUS<=top) { m->dy=-m->dy; m->y=(int16_t)((top-BR_RADIUS-1)*16); }
        else { m->dy=-m->dy; m->y=(int16_t)((top+BR_BRICK_H+BR_RADIUS)*16); }
        --m->bricks[at]; m->score+=10; if(!m->bricks[at]) --m->remaining;
        m->dirty[at>>3]|=(unsigned char)(1<<(at&7)); return BR_HIT;
    }
    return 0;
}
unsigned char br_tick(br_model* m) {
    unsigned char i; int oldx,oldy,offset;
    /* Instance-owned contact edges also keep Z80 conditional byte stores explicit. */
    m->event=0;
    memset(m->dirty,0,sizeof m->dirty); if(m->mode!=BR_PLAY) return 0; ++m->frames;
    for(i=0;i<4;++i) {
        oldx=m->x; oldy=m->y; m->x+=m->dx/4; m->y+=m->dy/4;
        if(m->x<(8+BR_RADIUS)*16) { m->x=(8+BR_RADIUS)*16; if(m->dx<0) m->dx=-m->dx; m->event|=BR_BOUNCE; }
        if(m->x>(312-BR_RADIUS)*16) { m->x=(312-BR_RADIUS)*16; if(m->dx>0) m->dx=-m->dx; m->event|=BR_BOUNCE; }
        if(m->y<(24+BR_RADIUS)*16) { m->y=(24+BR_RADIUS)*16; if(m->dy<0) m->dy=-m->dy; m->event|=BR_BOUNCE; }
        if(m->dy>0 && oldy<=(BR_PADDLE_Y-BR_RADIUS)*16 && m->y>=(BR_PADDLE_Y-BR_RADIUS)*16 &&
           m->x/16+BR_RADIUS>=m->paddle-BR_PADDLE_HALF && m->x/16-BR_RADIUS<m->paddle+BR_PADDLE_HALF) {
            offset=m->x/16-m->paddle;
            m->dx=offset< -16?-40:offset< -6?-24:offset>16?40:offset>6?24:m->dx<0?-12:12;
            m->dy=-(32+m->level*4); m->y=(BR_PADDLE_Y-BR_RADIUS-1)*16; m->event|=BR_BOUNCE;
        }
        if(m->y>(240+BR_RADIUS)*16) {
            --m->lives; if(m->lives) serve(m); else m->mode=BR_LOST;
            return m->event|BR_LIFE|(m->lives?0:BR_END);
        }
        m->event|=hit(m,oldx,oldy);
        if(!m->remaining) {
            if(m->level==5) { m->mode=BR_WON; return m->event|BR_END; }
            ++m->level; board(m); return m->event|BR_LEVEL;
        }
    }
    return m->event;
}
#ifndef BR_NO_REPLAY_HASH
static uint16_t hash_byte(uint16_t h,unsigned char v) { return (uint16_t)((h^v)*251U); }
uint16_t br_hash(const br_model* m) {
    uint16_t h=1; unsigned char i;
    h=hash_byte(h,m->level); h=hash_byte(h,m->lives); h=hash_byte(h,m->mode);
    h=hash_byte(h,(unsigned char)m->score); h=hash_byte(h,(unsigned char)(m->score>>8));
    h=hash_byte(h,(unsigned char)m->frames); h=hash_byte(h,(unsigned char)(m->frames>>8));
    h=hash_byte(h,(unsigned char)m->x); h=hash_byte(h,(unsigned char)(m->x>>8));
    h=hash_byte(h,(unsigned char)m->y); h=hash_byte(h,(unsigned char)(m->y>>8));
    h=hash_byte(h,(unsigned char)m->dx); h=hash_byte(h,(unsigned char)m->dy);
    h=hash_byte(h,(unsigned char)m->paddle); h=hash_byte(h,(unsigned char)(m->paddle>>8));
    h=hash_byte(h,m->remaining); for(i=0;i<BR_CELLS;++i) h=hash_byte(h,m->bricks[i]); return h;
}

#endif /* BR_NO_REPLAY_HASH */
