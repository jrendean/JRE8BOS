/* Host views of guest records. Decode each wire field explicitly below;
 * native host pointer/alignment sizes must never stand in for the guest ABI.
 * Reuse both independent frozen rasters, bypassing their guest layout asserts. */
#include <stdint.h>
#define RC_WALL_H
#define RC_FOREGROUND_H
#define RC_WALL_CALL
#define RC_FOREGROUND_CALL
typedef struct {uint8_t height,color,texture;uint8_t* pixels;} rc_wall;
typedef struct {
    uint16_t depth;
    int8_t center;
    uint8_t left,right,top,height,ink,kind,head,body,chest,feet;
} rc_billboard;
typedef struct {
    uint8_t* pixels;
    const rc_billboard* actors;
    const uint8_t* order;
    uint16_t depth;
    uint8_t column,count,flash;
} rc_foreground_work;
#include "wall_reference.c"
#include "foreground_reference.c"
static unsigned composed_wall_pc,composed_fg_pc,composed_wall_at;
static unsigned composed_ready,composed_checked;
static uint8_t composed_pixels[144];
static void composed_begin(unsigned pc,const emu_cpu_state* state) {
    if(pc==composed_wall_pc) composed_wall_at=state->hl;
    if(pc==composed_fg_pc) {
        rc_wall wall;
        rc_foreground_work fg;
        rc_billboard actors[8];
        uint8_t order[8];
        unsigned at=state->hl,source=peek(at+2),i;
        CHECK(composed_wall_at && !composed_ready);
        wall.height=machine->ram[composed_wall_at];
        wall.color=machine->ram[composed_wall_at+1];
        wall.texture=machine->ram[composed_wall_at+2];wall.pixels=composed_pixels;
        CHECK(wall.height>=2 && wall.height<=144 && wall.color>=2 && wall.color<=15 && wall.texture<=15);
        rc_wall_reference(&wall);
        if(plan_flag && machine->ram[plan_flag] && wall.height>=17)
            composed_pixels[(144-wall.height)/2+wall.height-1]=0x11;
        for(i=0;i<8;++i) {
            unsigned p=source+13*i;
            actors[i].depth=(uint16_t)peek(p);actors[i].center=(int8_t)machine->ram[p+2];
            actors[i].left=machine->ram[p+3];actors[i].right=machine->ram[p+4];
            actors[i].top=machine->ram[p+5];actors[i].height=machine->ram[p+6];
            actors[i].ink=machine->ram[p+7];actors[i].kind=machine->ram[p+8];
            actors[i].head=machine->ram[p+9];actors[i].body=machine->ram[p+10];
            actors[i].chest=machine->ram[p+11];actors[i].feet=machine->ram[p+12];
        }
        fg.count=machine->ram[at+9];CHECK(fg.count<=8);
        source=peek(at+4);
        for(i=0;i<fg.count;++i){order[i]=machine->ram[source+i];CHECK(order[i]<8);}
        fg.pixels=composed_pixels;fg.actors=actors;fg.order=order;
        fg.depth=(uint16_t)peek(at+6);fg.column=machine->ram[at+8];fg.flash=machine->ram[at+10];
        CHECK(fg.column<80);rc_foreground_reference(&fg);composed_ready=1;
    }
}
