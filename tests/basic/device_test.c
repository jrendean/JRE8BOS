#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../src/apps/os/basic/basic_runtime.h"
#include "../../src/apps/os/basic/basic_value.h"
#include "app_platform_vera.h"
#include "app_bitmap.h"
extern const basic_device_api app_overlay_api;
#ifdef DEVICE_Z80_TEST
volatile unsigned int device_test_failure;
volatile unsigned char device_test_finished;
void device_test_stop(void) { device_test_finished=1; for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { device_test_failure=__LINE__; device_test_stop(); } } while(0)
#endif
static basic_runtime runtime;
static unsigned char registers[32],viewport[4]={0,160,0,240},palette[512],original[512],psg[64],sprite[40];
/* Sparse bitmap backing: nearby nibble/line/circle assertions use distinct
 * cells. Guest acceptance additionally checks the full real VERA image. */
static unsigned char bitmap[1024],backing[1024];
static unsigned long address;
static unsigned int bitmap_writes,clears,polls,ready_after=3,checks,abort_after;
static unsigned char require_text_clear;
static unsigned char fail_read,fail_write,input_at,input_count;
static os_input_event_t input[10];
static unsigned char checkpoint(void) { return (unsigned char)(abort_after && ++checks>=abort_after); }
static unsigned char next_event(os_input_event_t* e) {
    if(input_at==input_count) return 0; *e=input[input_at++]; return 1;
}
static unsigned char read_object(unsigned char object,unsigned int offset,unsigned char* data,unsigned int length,unsigned int* done) {
    assert(object==1 && offset>=BASIC_STATE_OFFSET && offset-BASIC_STATE_OFFSET+length<=sizeof backing);
    if(fail_read) return MEMORY_BANK_BAD_RANGE;
    memcpy(data,backing+offset-BASIC_STATE_OFFSET,length); *done=length; return MEMORY_BANK_OK;
}
static unsigned char write_object(unsigned char object,unsigned int offset,const unsigned char* data,unsigned int length,unsigned int* done) {
    assert(object==1 && offset>=BASIC_STATE_OFFSET && offset-BASIC_STATE_OFFSET+length<=sizeof backing);
    if(fail_write) return MEMORY_BANK_BAD_RANGE;
    memcpy(backing+offset-BASIC_STATE_OFFSET,data,length); *done=length; return MEMORY_BANK_OK;
}
static void clear(void) { assert(registers[13]==0x60); ++clears; }
void app_platform_vera_write_reg(unsigned char r,unsigned char v) {
    if(r==6) assert(0); /* No CPU IRQ setup. */
    if(r==7) { assert(v==1); registers[7]&=0xFE; polls=0; return; }
    if(r>=9 && r<=12 && registers[5]==2) { viewport[r-9]=v; return; }
    registers[r]=v;
    if(r==0) address=(address&0x1FF00UL)|v;
    if(r==1) address=(address&0x100FFUL)|((unsigned long)v<<8);
    if(r==2) address=(address&0xFFFFUL)|((unsigned long)(v&1)<<16);
    if(r==3) {
        if(address>=0x10000UL && address<0x19600UL) {
            if(require_text_clear) assert(registers[13]==0x60);
            bitmap[(unsigned int)address&1023]=v; ++bitmap_writes;
        }
        else if(address>=0x1FA00UL && address<0x1FC00UL) palette[(unsigned int)(address-0x1FA00UL)]=v;
        else if(address>=0x1F9C0UL && address<0x1FA00UL) psg[(unsigned char)(address-0x1F9C0UL)]=v;
        else { assert(address>=0x1FC00UL && address<0x1FC28UL); sprite[(unsigned char)(address-0x1FC00UL)]=v; }
        if(registers[2]&0x10) ++address;
    }
}
unsigned char app_platform_vera_read_reg(unsigned char r) {
    unsigned char value;
    if(r==7) { ++polls; if(ready_after && polls>=ready_after) registers[7]|=1; return registers[7]; }
    if(r>=9 && r<=12 && registers[5]==2) return viewport[r-9];
    if(r!=3) return registers[r];
    if(address>=0x10000UL && address<0x19600UL) value=bitmap[(unsigned int)address&1023];
    else { assert(address>=0x1FA00UL && address<0x1FC00UL); value=palette[(unsigned int)(address-0x1FA00UL)]; }
    /* Deliberately stalled DATA0 read increment. */
    return value;
}
static void command(const char* text,unsigned char error) {
    runtime.interpreter.cursor=text; runtime.interpreter.error=0; runtime.service_operation=0;
    app_overlay_api.execute(&runtime); assert(runtime.interpreter.error==error);
}
static void check_stopped(void) {
    unsigned char i; assert(!runtime.graphics && !runtime.audio && registers[13]==0x60);
    for(i=0;i<64;++i) assert(psg[i]==0);
    for(i=0;i<4;++i) assert(sprite[app_vera_app_sprite_index(i)*8+6]==0);
    for(i=8;i<16;++i) assert(sprite[i]==0xA5);
}
static void run(void) {
    unsigned int i,writes;
    memset(sprite+8,0xA5,8);
    /* Exercise the actual shared helpers with both production compilers,
     * including high-bit bytes and punctuation around ASCII letter ranges. */
    for(i=0;i<256;++i) {
        unsigned char expected=(unsigned char)i;
        unsigned char alphabet=(unsigned char)((i>='A' && i<='Z') || (i>='a' && i<='z'));
        char token[7]="pRiNt";
        char branch[6]="eLsE";
        char whitespace[4]={' ','\t',0,0};
        if(i>='a' && i<='z') expected=(unsigned char)(i-32);
        assert((unsigned char)basic_upper((char)i)==expected);
        assert(basic_letter((char)i)==alphabet);
        token[5]=(char)i; token[6]=0;
        assert((basic_token(token,"PRINT")!=0)==(!alphabet && !(i>='0' && i<='9') && i!='$'));
        branch[4]=(char)i; branch[5]=0;
        assert(basic_boundary(branch)==(!alphabet && !(i>='0' && i<='9') && i!='$'));
        whitespace[2]=(char)i; runtime.interpreter.cursor=whitespace;
        basic_spaces(&runtime.interpreter);
        assert(runtime.interpreter.cursor==whitespace+((i==' ' || i=='\t')?3:2));
        assert(basic_boundary(whitespace)==(i==0 || i==':' || i==' ' || i=='\t'));
        token[0]=(char)i; token[5]=0;
        assert((basic_token(token,"PRINT")!=0)==(i=='P' || i=='p'));
        assert(!basic_token(token,"print"));
    }
    os->mem_bank_object_read=read_object; os->mem_bank_object_write=write_object; os->vera_clear=clear;
    runtime.service_store=1; runtime.event=next_event; runtime.interpreter.host.cancel=checkpoint;
    registers[9]=0x11; registers[10]=0x80; registers[11]=0x40;
    registers[13]=0x60; registers[15]=0x78; registers[7]=0x0E;
    for(i=0;i<512;++i) palette[i]=(unsigned char)i;
    palette[0]=palette[1]=0; palette[30]=0xBB; palette[31]=0x0B; memcpy(original,palette,512);
    input[0].type=INPUT_ADAPTER_MSG_SNES_STATE; input[0].device=1; input[0].value_lo=0x81; input[0].value_hi=1;
    input[1].type=INPUT_ADAPTER_MSG_MOUSE_MOVE; input[1].device=5; input[1].value_lo=20; input[1].value_hi=246;
    input[2].type=INPUT_ADAPTER_MSG_MOUSE_WHEEL; input[2].device=5; input[2].value_lo=255;
    input[3].type=INPUT_ADAPTER_MSG_MOUSE_BTN; input[3].device=5; input[3].value_lo=5;
    input_count=4; command("POLL",0);
    assert(runtime.values[0]==8 && runtime.values[4]==257 && runtime.values[8]==20 && runtime.values[9]==-10);
    assert(runtime.values[10]==-1 && runtime.values[11]==5);
    command("POLL",0); assert(!runtime.values[8] && !runtime.values[9] && !runtime.values[10] && runtime.values[11]==5);
    input_at=0; input_count=1; input[0].type=INPUT_ADAPTER_MSG_STATUS; input[0].device=0;
    input[0].value_lo=INPUT_ADAPTER_STATUS_INPUT_LOST; input[0].value_hi=0;
    command("POLL",0); assert(runtime.values[0]==0 && runtime.values[11]==0 && runtime.values[12]==1);
    input_at=0; input_count=5; input[1]=input[0]; input[2]=input[0];
    input[3].type=INPUT_ADAPTER_MSG_MOUSE_MOVE; input[3].device=5;
    input[3].value_lo=9; input[3].value_hi=254;
    input[4].type=INPUT_ADAPTER_MSG_MOUSE_BTN; input[4].device=5;
    input[4].value_lo=2; input[4].value_hi=0;
    command("POLL",0);
    assert(input_at==input_count && runtime.values[8]==9 && runtime.values[9]==-2);
    assert(runtime.values[11]==2 && runtime.values[12]==1);
    command("POLL",0); assert(!runtime.values[8] && !runtime.values[12] && runtime.values[11]==2);
    require_text_clear=1;
    command("SCREEN 1",0); assert(runtime.graphics && registers[13]==6);
    require_text_clear=0;
    command("CLS 2",0); command("COLOR 10",0); command("PSET 0,0",0); command("PSET 1,0,7",0);
    assert(bitmap[0]==0xA7);
    command("PSET 319,239,15",0); assert(bitmap[511]==0x2F);
    command("LINE 0,1,3,1,3",0); assert(bitmap[160]==0x33 && bitmap[161]==0x33);
    assert(app_bitmap_circle(0,0,2,4,0)); command("PALETTE 1,4095",0); assert(palette[2]==255 && palette[3]==15);
    writes=bitmap_writes; command("PSET 320,0",BASIC_RANGE); assert(bitmap_writes==writes); check_stopped();
    assert(!memcmp(palette,original,512));
    command("SOUND 0,1181,32",0); assert(runtime.audio && psg[0]==0x9D && psg[1]==4 && psg[2]==0xE0 && psg[3]==63);
    command("SOUND 16,1181,32",BASIC_RANGE); check_stopped();
    command("EFFECT 0,1",0); assert(psg[0]==0x9D && psg[1]==4 && psg[2]==0xD8);
    command("FRAME 11",0); command("POLL",0); assert(psg[0]==0x9D && psg[1]==4);
    command("FRAME",0); assert(psg[0]==0x3A && psg[1]==9);
    command("SOUND 1,1181,16",0); command("FRAME 12",0);
    assert(!psg[0] && !psg[2] && psg[6]==0xD0); /* Other channels survive completion. */
    command("EFFECT 0,3:FRAME 24",0); assert(psg[2]==0x98);
    command("FRAME 24",0); assert(!psg[2]);
    command("EFFECT 0,3:FRAME 1:SOUND 0,2362,24",0);
    command("FRAME 60",0); assert(psg[0]==0x3A && psg[1]==9 && psg[2]==0xD8);
    command("EFFECT 2,2",0); assert(psg[11]==0xC0);
    command("EFFECT 4,1",0); assert(!psg[10] && psg[18]==0xD8);
    command("MUTE:FRAME 60",0); assert(!psg[2] && !psg[6] && !psg[18]);
    command("EFFECT 0,4",BASIC_RANGE); check_stopped();
    command("EFFECT 16,1",BASIC_RANGE); check_stopped();
    command("EFFECT -1,1",BASIC_RANGE); check_stopped();
    command("EFFECT 0",BASIC_SYNTAX); check_stopped();
    command("EFFECT 0,1",0); ready_after=0;
    command("FRAME",BASIC_FRAME_TIMEOUT); check_stopped(); ready_after=3;
    command("FRAME 60",0); assert(!psg[2]); /* A failed wait cannot resurrect it. */
    command("EFFECT 0,1",0); checks=0; abort_after=2;
    command("FRAME 60",BASIC_BREAK); check_stopped(); abort_after=0;
    command("SCREEN 1",0); command("SOUND 1,1181,32,63,1",0); assert(psg[6]==0x60);
    command("SCREEN 0",0); check_stopped();
    /* SPRITE parsing lives in BASICMEM and is covered by both CPU guests. */
    command("SCREEN 1:CLS 2:COLOR 10:PSET 0,0:PSET 1,0,7",0);
    assert(bitmap[0]==0xA7 && !*runtime.interpreter.cursor);
    command("PSET 2,0,6:PRINT 1",0);
    assert(*runtime.interpreter.cursor==':' && bitmap[1]==0x62);
    command("PSET 2,0,6:PSET LEN(\"X\"),0",0);
    assert(*runtime.interpreter.cursor==':' && !strncmp(runtime.interpreter.cursor,":PSET",5));
    command("PSET 2,0,6 ELSE PSET 3,0,7",0);
    assert(!strncmp(runtime.interpreter.cursor,"ELSE",4));
    command("PSET 0,0,4:PSET 320,0,3",BASIC_RANGE); check_stopped();
    command("SCREEN 1",0); checks=0; abort_after=1;
    command("COLOR 3:PSET 1,1",BASIC_BREAK); check_stopped(); abort_after=0;
    command("FRAME",0); assert(polls==3 && (registers[7]&14)==14);
    ready_after=0; command("FRAME",BASIC_FRAME_TIMEOUT); assert(polls==4096);
    ready_after=3; abort_after=3; checks=0; command("SCREEN 1",BASIC_BREAK); check_stopped(); abort_after=0;
    command("SCREEN 1",0); fail_read=1; command("POLL",BASIC_IO); check_stopped(); fail_read=0;
    command("SCREEN 1",0); fail_write=1; command("PSET 0,0",BASIC_IO); check_stopped(); fail_write=0;
    command("POLL 1",BASIC_SYNTAX); command("SOUND 0,1,64",BASIC_RANGE); command("FRAME 0",BASIC_RANGE);
    assert(clears>=5);
    writes=bitmap_writes;
    assert(!app_bitmap_line(32767,0,(-32767-1),0,1,0));
    assert(!app_bitmap_circle(0,0,-1,1,0) && !app_bitmap_circle(0,0,320,1,0));
    assert(!app_bitmap_clear(16,0) && bitmap_writes==writes);
    assert(app_bitmap_clear(3,0));
    assert(bitmap_writes==(unsigned int)(writes+38400u) && address==0x19600UL);
    for(i=0;i<sizeof bitmap;++i) assert(bitmap[i]==0x33);
    writes=bitmap_writes; abort_after=2; checks=0;
    assert(!app_bitmap_clear(4,checkpoint));
    assert(bitmap_writes==(unsigned int)(writes+256u) && address==0x10100UL);
    abort_after=0;
}
#ifdef DEVICE_Z80_TEST
void system_main(void) { run(); device_test_finished=1; device_test_stop(); }
#else
int main(void) { run(); puts("PASS: BASIC input, graphics, sound, frame bounds and failure cleanup"); return 0; }
#endif
