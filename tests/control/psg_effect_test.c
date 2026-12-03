#include "app_psg_effect.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned char registers[64],address,increment;
static unsigned int writes;
static app_psg_effect a,b;
static app_psg_step many[255];
static const app_psg_step notes[]={
    {1181,2,24,63,0x40},{2362,3,16,0x80,0x80},{0,1,0,0,0}
};
#ifdef EFFECT_Z80_TEST
volatile unsigned int effect_test_failure;
volatile unsigned char effect_test_finished;
void effect_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { effect_test_failure=__LINE__; effect_test_stop(); } } while(0)
#endif
/* Mock only the VERA transport: exercise the production PSG register writer. */
void app_vera_set_vram_addr(unsigned long addr,unsigned char inc) {
    assert(addr>=0x1F9C0UL && addr<0x1FA00UL);
    address=(unsigned char)(addr-0x1F9C0UL); increment=(unsigned char)(inc==0x10);
}
void app_platform_vera_write_reg(unsigned char reg,unsigned char value) {
    assert(reg==3 && address<64);
    registers[address]=value; ++writes;
    address+=increment;
}
static void expect(unsigned char channel,const app_psg_step* step) {
    unsigned char n=(unsigned char)(channel*4);
    assert(registers[n]==(unsigned char)step->frequency);
    assert(registers[n+1]==(unsigned char)(step->frequency>>8));
    assert(registers[n+2]==(unsigned char)(step->route|step->volume));
    assert(registers[n+3]==step->waveform);
}
static void silent(unsigned char channel) {
    unsigned char n=(unsigned char)(channel*4);
    assert(!registers[n] && !registers[n+1] && !registers[n+2] && !registers[n+3]);
}
static void run(void) {
    unsigned int before;
    unsigned char i;
    app_psg_step invalid[2];
    app_psg_effect_init(&a); app_psg_effect_init(&b);
    memset(registers,0xA5,sizeof(registers)); writes=0;
    assert(!app_psg_effect_tick(&a,65535U));
    app_psg_effect_stop(&a); assert(!writes);
    assert(!app_psg_effect_start(&a,16,notes,3));
    assert(!app_psg_effect_start(&a,0,0,3));
    assert(!app_psg_effect_start(&a,0,notes,0)); assert(!writes);
    assert(app_psg_effect_start(&a,3,notes,3)); expect(3,&notes[0]);
    before=writes; assert(app_psg_effect_tick(&a,0)); assert(writes==before);
    assert(app_psg_effect_tick(&a,1)); assert(a.remaining==1 && writes==before);
    assert(app_psg_effect_tick(&a,1)); expect(3,&notes[1]); assert(a.remaining==3);
    assert(app_psg_effect_tick(&a,3)); expect(3,&notes[2]);
    assert(!app_psg_effect_tick(&a,1)); silent(3);
    before=writes; app_psg_effect_stop(&a); assert(writes==before);
    for(i=0;i<64;++i) if(i<12 || i>=16) assert(registers[i]==0xA5);

    /* Simultaneous states, replacement across channels, explicit cancellation. */
    assert(app_psg_effect_start(&a,0,notes,3));
    assert(app_psg_effect_start(&b,15,notes,3));
    assert(app_psg_effect_tick(&a,4)); expect(0,&notes[1]); assert(a.remaining==1);
    expect(15,&notes[0]);
    assert(app_psg_effect_start(&a,2,notes,3)); silent(0); expect(2,&notes[0]);
    app_psg_effect_stop(&a); silent(2); expect(15,&notes[0]);

    /* Invalid replacement, including late invalid steps, must preserve sound. */
    invalid[0]=notes[0]; invalid[1]=notes[1]; before=writes;
    invalid[1].duration=0;
    assert(!app_psg_effect_start(&b,4,invalid,2));
    invalid[1].duration=1; invalid[1].volume=64;
    assert(!app_psg_effect_start(&b,4,invalid,2));
    invalid[1].volume=63; invalid[1].route=0xC1;
    assert(!app_psg_effect_start(&b,4,invalid,2));
    assert(writes==before && b.channel==15 && b.remaining==2 && b.index==0);
    expect(15,&notes[0]);
    assert(!app_psg_effect_tick(&b,65535U)); silent(15);
    assert(writes==before+6); /* No transient writes for skipped notes. */

    /* Maximum duration/frequency/waveform, exact-end timing and silent step. */
    invalid[0].duration=65535U; invalid[0].frequency=65535U;
    invalid[0].volume=63; invalid[0].waveform=255; invalid[0].route=0xC0;
    assert(app_psg_effect_start(&a,15,invalid,1)); expect(15,&invalid[0]);
    before=writes; assert(app_psg_effect_tick(&a,65534U));
    assert(a.remaining==1 && writes==before);
    assert(!app_psg_effect_tick(&a,1)); silent(15);

    /* Maximum step count: tick work is bounded, no byte-index wrap/loop. */
    for(i=0;i<255;++i) { many[i]=notes[0]; many[i].duration=1; }
    assert(app_psg_effect_start(&a,1,many,255)); before=writes;
    assert(app_psg_effect_tick(&a,254)); assert(a.index==254 && a.remaining==1);
    assert(writes==before+6);
    assert(!app_psg_effect_tick(&a,1)); silent(1);
    assert(app_psg_effect_start(&a,1,many,255)); before=writes;
    assert(!app_psg_effect_tick(&a,65535U)); silent(1); assert(writes==before+6);
    /* Restart after completion and cancellation, then all state is inactive. */
    assert(app_psg_effect_start(&a,4,notes,3)); app_psg_effect_stop(&a);
    assert(app_psg_effect_start(&a,4,notes,3));
    assert(!app_psg_effect_tick(&a,6)); silent(4);
    assert(!a.count && !a.steps && !a.remaining);
}
#ifdef EFFECT_Z80_TEST
void system_main(void) { run(); effect_test_finished=1; effect_test_stop(); }
#else
int main(void) { run(); puts("PASS: PSG effects timing, ownership, validation, skipped notes and cleanup"); return 0; }
#endif
