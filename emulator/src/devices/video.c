/* Sprite priority/collision rules follow VERA rev4 RTL (c) 2022 Frank van den
 * Hoef, MIT. See third_party/vera-reference for the pinned source and notice. */
#include "jre8emu/video.h"
#include <string.h>

static unsigned byte(const emu_vera *v,unsigned address)
{ return v->vram[address&0x1ffffu]; }
static unsigned sprite_byte(const emu_vera *v,unsigned index)
{ return v->profile!=EMU_VERA_REV4?v->sprite_attrs[index]:byte(v,0x1fc00+index); }
static unsigned packed(const emu_vera *v,unsigned base,unsigned pixel,unsigned bpp)
{
    unsigned bit=pixel*bpp;
    return (byte(v,base+bit/8)>>(8-bpp-bit%8))&((1u<<bpp)-1);
}
static unsigned palette_offset(unsigned color,unsigned offset)
{ return color && color<16?color+16*offset:color; }
static unsigned layer(const emu_vera *v,unsigned index,unsigned x,unsigned y)
{
    const uint8_t *r=v->regs+13+index*7;
    unsigned config=r[0],bpp=1u<<(config&3),base=(unsigned)(r[2]&0xfc)<<9;
    unsigned color,attr,tile,tx,ty,w,h,mapw,maph,entry;
    if(config&4) {
        w=(r[2]&1)?640:320;
        color=packed(v,base,y*w+x,bpp);
        /* Rev4 applies the bitmap palette offset only to 2/4/8 bpp. */
        return bpp==1?color:palette_offset(color,r[4]&15);
    }
    w=(r[2]&1)?16:8; h=(r[2]&2)?16:8;
    mapw=32u<<((config>>4)&3); maph=32u<<(config>>6);
    x=(x+r[3]+((unsigned)(r[4]&15)<<8))%(mapw*w);
    y=(y+r[5]+((unsigned)(r[6]&15)<<8))%(maph*h);
    entry=((unsigned)r[1]<<9)+2*((y/h)*mapw+x/w);
    tile=byte(v,entry); attr=byte(v,entry+1); tx=x%w; ty=y%h;
    if(bpp==1) {
        color=packed(v,base+tile*w*h/8,ty*w+tx,1);
        return (config&8)?(color?attr:0):(color?(attr&15):(attr>>4));
    }
    tile|=(attr&3)<<8;
    if(attr&4) tx=w-1-tx;
    if(attr&8) ty=h-1-ty;
    color=packed(v,base+tile*w*h*bpp/8,ty*w+tx,bpp);
    return palette_offset(color,(attr>>4)|((v->profile!=EMU_VERA_REV4 && (config&8))?8:0));
}
uint8_t emu_vera_sprite_line(const emu_vera *v,unsigned y,uint16_t *line)
{
    unsigned i,x,search_tick=0,renderer_ready=0;
    /* The rev4 state machines stop after clock 798. A word fetch waits one
     * clock for the registered VRAM acknowledgement, then one for the
     * renderer to latch the word. Contention can delay the acknowledgement. */
    const unsigned last_tick=798;
    uint8_t collisions=0;
    memset(line,0,EMU_VIDEO_WIDTH*sizeof *line);
    for(i=0;i<128 && search_tick<=last_tick;++i) {
        unsigned at=i*8,a=sprite_byte(v,at+6),size=sprite_byte(v,at+7),depth=(a>>2)&3;
        unsigned sx=sprite_byte(v,at+2)+((sprite_byte(v,at+3)&3)<<8);
        unsigned sy=sprite_byte(v,at+4)+((sprite_byte(v,at+5)&3)<<8);
        unsigned w=8u<<((size>>4)&3),h=8u<<(size>>6),dy=(y-sy)&1023;
        unsigned mode=sprite_byte(v,at+1),bpp=(mode&128)?8:4;
        unsigned base=(sprite_byte(v,at)|((mode&15)<<8))<<5;
        unsigned pixel_tick,pixels_per_word=32/bpp;
        if(!depth || dy>=h) { ++search_tick; continue; }
        if(search_tick<renderer_ready) search_tick=renderer_ready;
        /* Two attribute states, start, then two waits for the first word. The
         * search can skip inactive entries while the renderer is busy. */
        pixel_tick=search_tick+5;
        search_tick+=2;
        renderer_ready=pixel_tick+w+2*((w-1)/pixels_per_word);
        if(a&2) dy=h-1-dy;
        for(x=0;x<w;++x) {
            unsigned dx=(sx+x)&1023,color;
            if(pixel_tick+x+2*(x/pixels_per_word)>last_tick) break;
            if(dx>=EMU_VIDEO_WIDTH) continue;
            color=packed(v,base,dy*w+((a&1)?w-1-x:x),bpp);
            if(!color) continue;
            collisions|=(uint8_t)((line[dx]>>12)&(a>>4));
            /* Rev4 RTL prefers higher Z, then lower sprite index for equal Z.
             * Only winning pixels write the accumulated collision mask. */
            if(!line[dx] || depth>((line[dx]>>8)&3u))
                line[dx]=(uint16_t)(((line[dx]&0xf000)|((a&0xf0)<<8))|(depth<<8)|palette_offset(color,size&15));
        }
    }
    return collisions;
}
void emu_vera_render(const emu_vera *v,uint32_t *pixels)
{
    if(v->scanout.valid) {
        for(unsigned n=0;n<EMU_VIDEO_WIDTH*EMU_VIDEO_HEIGHT;++n) {
            unsigned rgb=v->scanout.frame[n];
            pixels[n]=((rgb&0xf00)<<12)|((rgb&0xf00)<<8)|((rgb&0xf0)<<8)|((rgb&0xf0)<<4)|((rgb&15)<<4)|(rgb&15);
        }
        return;
    }
    uint32_t palette[256]; uint16_t sprite_line[EMU_VIDEO_WIDTH];
    unsigned x,y,i,video=v->composer[0][0];
    unsigned left=v->composer[1][0]*4,right=v->composer[1][1]*4;
    unsigned top=v->composer[1][2]*2,bottom=v->composer[1][3]*2;
    for(i=0;i<256;++i) {
        unsigned gb=v->profile!=EMU_VERA_REV4?v->palette[i*2]:byte(v,0x1fa00+i*2);
        unsigned r=(v->profile!=EMU_VERA_REV4?v->palette[i*2+1]:byte(v,0x1fa01+i*2))&15;
        palette[i]=(r*17<<16)|((gb>>4)*17<<8)|(gb&15)*17;
    }
    for(y=0;y<EMU_VIDEO_HEIGHT;++y) {
        unsigned py=y>=top?(y-top)*v->composer[0][2]/128:0;
        if(video&64) (void)emu_vera_sprite_line(v,py,sprite_line);
        for(x=0;x<EMU_VIDEO_WIDTH;++x) {
            unsigned color=v->composer[0][3],p,px;
            if(!(video&3)) { pixels[y*EMU_VIDEO_WIDTH+x]=0; continue; }
            if(x>=left && x<right && y>=top && y<bottom) {
                px=(x-left)*v->composer[0][1]/128; color=0;
                p=(video&64) && px<EMU_VIDEO_WIDTH?sprite_line[px]:0;
                if(((p>>8)&3)==1) color=p&255;
                if(video&16) { i=layer(v,0,px,py); if(i) color=i; }
                if(((p>>8)&3)==2) color=p&255;
                if(video&32) { i=layer(v,1,px,py); if(i) color=i; }
                if(((p>>8)&3)==3) color=p&255;
            }
            pixels[y*EMU_VIDEO_WIDTH+x]=palette[color];
        }
    }
}
