#ifndef BRICKRUN_MODEL_H
#define BRICKRUN_MODEL_H
#include <stdint.h>
#define BR_COLS 8
#define BR_ROWS 5
#define BR_CELLS 40
#define BR_PADDLE_Y 216
#define BR_PADDLE_HALF 24
#define BR_RADIUS 3
#define BR_BRICK_X 8
#define BR_BRICK_Y 40
#define BR_BRICK_DX 38
#define BR_BRICK_DY 14
#define BR_BRICK_W 36
#define BR_BRICK_H 10
#define BR_SERVE 0
#define BR_PLAY 1
#define BR_WON 2
#define BR_LOST 3
#define BR_BOUNCE 1
#define BR_HIT 2
#define BR_LIFE 4
#define BR_LEVEL 8
#define BR_END 16
typedef struct {
    int16_t x,y,dx,dy,paddle; /* Ball position/velocity Q4; paddle pixels. */
    uint16_t score,frames;
    uint8_t level,lives,mode,remaining,event,bricks[BR_CELLS],dirty[5];
} br_model;
void br_new(br_model*);
void br_move(br_model*,int position);
void br_launch(br_model*);
/* One simulation frame, four bounded collision substeps, no I/O. */
unsigned char br_tick(br_model*);
uint16_t br_hash(const br_model*); /* Explicit fields, not struct padding. */
#endif
