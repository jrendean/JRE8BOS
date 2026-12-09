#ifndef RC_DDA_H
#define RC_DDA_H
#include <stdint.h>
#include <stddef.h>
/* Private packed C work record. Native kernels update sx/sy, mx/my and the
 * three result fields exactly as the portable loop; directions stay fixed. */
typedef struct {
    uint16_t sx,sy,tx,ty;
    uint8_t mx,my;
    int8_t stepx,stepy;
    uint16_t distance;
    uint8_t side,material;
    const uint8_t* map;
} rc_dda;
typedef char rc_dda_layout[(sizeof(rc_dda)==18 && offsetof(rc_dda,map)==16)?1:-1];
#ifdef _Z80
#define RC_DDA_CALL __z88dk_fastcall
#else
#define RC_DDA_CALL
#endif
void rc_dda_walk(rc_dda* d) RC_DDA_CALL;
#endif
