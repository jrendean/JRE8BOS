#include "model.h"
#include <string.h>
/* Original map and implementation. Integer grid DDA is a standard algorithm;
 * no external engine code or game resources are included. Border checks remain
 * active even though the designed map is enclosed. Positions are Q8 cells. */
uint8_t rc_map[256];
uint8_t rc_stage;
/* Original later-zone geometry. Toggle twenty-four interior cells in the packed
 * base arena; borders, door, key/medkit and exit cells stay fixed. */
static const uint8_t zone_edits[48]={
    50,85,106,164,186,211,38,54,70,105,121,200,
    43,59,84,180,214,218,86,74,75,165,181,188,
    35,59,100,180,219,214,53,69,88,104,169,204,
    34,85,106,164,211,218,72,101,102,171,187,179
};
static const uint8_t layout[64]={
 0x55,0x55,0x55,0x55,
 0x01,0x00,0x00,0x40,
 0xA1,0x00,0xF0,0x40,
 0x21,0x00,0xC0,0x40,
 0x01,0x00,0x00,0x40,
 0x01,0x0A,0x30,0x40,
 0x01,0x02,0x30,0x40,
 0x01,0x00,0x00,0x40,
 0x01,0x00,0x00,0x40,
 0x55,0x55,0x55,0x55,
 0x01,0x01,0x10,0x40,
 0x01,0x01,0x10,0x40,
 0x01,0x00,0x00,0x40,
 0xA1,0xF0,0xA0,0x50,
 0x01,0x00,0x00,0x40,
 0x55,0x55,0x55,0x55,
};
#ifndef RC_SINE_NATIVE
static const uint16_t quarter_sine[17]={0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256};
int16_t rc_sin(uint8_t angle) {
    uint8_t i=angle&63;
    uint16_t value;
    if(i>32) i=64-i;
    value=quarter_sine[i>>1];
    if(i&1) value=(uint16_t)((value+quarter_sine[(i>>1)+1])>>1);
    if(angle&64) return -(int16_t)value;
    return (int16_t)value;
}
#endif
#if !defined(RC_ENGINE_MODULE) || !defined(RC_PROJECT_NATIVE)
int16_t rc_q8(int32_t product) {
    if(product<0) return (int16_t)-(int16_t)((uint32_t)(-product)>>8);
    return (int16_t)((uint32_t)product>>8);
}
#endif
uint8_t rc_cell(int16_t x,int16_t y) {
    if(x<0 || y<0 || x>=4096 || y>=4096) return 1;
    return rc_map[(uint16_t)((y>>4)&0xF0)+(uint16_t)(x>>8)];
}
/* Four two-bit cells per byte. Decode only at scene transitions, then apply
 * the two special materials; the resident mutable map stays byte-addressed. */
void rc_restore_level(const rc_game* g) {
    uint8_t i,j,value,at=0;
    rc_stage=g && g->level<RC_LEVELS?g->level:0;
    for(i=0;i<64;++i) {
        value=layout[i];
        for(j=0;j<4;++j) {rc_map[at++]=value&3;value>>=2;}
    }
    if(rc_stage) {
        at=rc_stage==1?0:24;
        for(i=0;i<24;++i) {value=zone_edits[at++];rc_map[value]=(uint8_t)!rc_map[value];}
    }
    rc_map[222]=4;rc_map[RC_DOOR_INDEX]=g && g->door_open?0:5;
}
void rc_new(rc_player* p) {rc_restore_level(0);p->x=7*256+128;p->y=12*256+128;p->angle=96;}
/* Exact grid line-of-sight: compare cross-products instead of normalizing a
 * direction with two signed long divisions. No texture or perspective work. */
uint8_t rc_visible(const rc_player* p,int16_t x,int16_t y) {
#ifdef RC_CELL_BYTES
    /* Q8 cell high bytes are a bijection of signed -128..127. Outside-map
     * values remain >=16 after conversion; a wrapped step is checked before
     * a map read, exactly as in the full-width reference. */
    uint8_t mx=(uint8_t)(p->x>>8),my=(uint8_t)(p->y>>8),tx=(uint8_t)(x>>8),ty=(uint8_t)(y>>8);
    int8_t stepx=1,stepy=1;
#else
    int16_t mx=p->x>>8,my=p->y>>8,tx=x>>8,ty=y>>8,stepx=1,stepy=1;
#endif
    int16_t dx=x-p->x,dy=y-p->y;
    uint16_t ax,ay;
    uint32_t sx,sy,ix,iy;
    uint8_t n;
    if(dx<0) {stepx=-1;dx=-dx;}if(dy<0) {stepy=-1;dy=-dy;}
    ax=(uint16_t)dx;ay=(uint16_t)dy;
    sx=(uint32_t)(stepx<0?(p->x&255):256-(p->x&255))*ay;
    sy=(uint32_t)(stepy<0?(p->y&255):256-(p->y&255))*ax;
    ix=(uint32_t)ay<<8;iy=(uint32_t)ax<<8;
    for(n=0;n<32;++n) {
        if(mx==tx && my==ty) return 1;
        if(mx!=tx && (my==ty || sx<sy)) {mx+=stepx;sx+=ix;}
        else {my+=stepy;sy+=iy;}
#ifdef RC_CELL_BYTES
        if(mx>=16 || my>=16 || rc_map[(uint8_t)((my<<4)|mx)]) return 0;
#else
        if(mx<0 || my<0 || mx>=16 || my>=16 || rc_map[(uint16_t)my*16+mx]) return 0;
#endif
    }
    return 0;
}
