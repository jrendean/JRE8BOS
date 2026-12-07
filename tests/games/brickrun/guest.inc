/* Reuse the existing ROM/shell/serial/input/video harness; no second emulator. */
#include "../../../src/apps/games/brickrun/model.h"
#include "../../../src/apps/games/brickrun/motion.h"
#include <stddef.h>
static unsigned int br_address;
static unsigned int br_tick_pc,br_wait_pc,br_motion_last,br_motion_max,br_motion_samples;
static unsigned char br_motion_record,br_wait_seen;
static unsigned int br_render_pc;
static unsigned char br_profile_record;
static uint64_t br_phase_tick,br_phase_render,br_phase_wait,br_phase_next;
static unsigned int br_symbol(const char* path,const char* name) {
    FILE* map=fopen(path,"r");char line[512];unsigned int address=0;CHECK(map);
    while(fgets(line,sizeof line,map)) {
        char* found=strstr(line,name);if(!found) continue;
        if(sscanf(found+strlen(name)," = $%x",&address)==1 || sscanf(found+strlen(name)," %x",&address)==1) break;
    }
    CHECK(fclose(map)==0 && address>=0x2d00 && address<0x7d00);return address;
}
static unsigned int br_field(unsigned int offset,unsigned char wide) {
    uint8_t low,high=0;
    CHECK(emu_machine_peek(machine,EMU_MEMORY,(uint16_t)(br_address+offset),&low)==EMU_OK);
    if(wide) CHECK(emu_machine_peek(machine,EMU_MEMORY,(uint16_t)(br_address+offset+1),&high)==EMU_OK);
    return low|((unsigned int)high<<8);
}
#define BR_VALUE(field) br_field((unsigned int)offsetof(br_model,field),sizeof(((br_model*)0)->field)==2)
static void br_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    (void)context;CHECK(result==EMU_OK);
    if(!cycle->active || !cycle->sync || cycle->bus.space!=EMU_MEMORY || cycle->bus.direction!=EMU_READ) return;
    if(br_profile_record) {
        if(cycle->bus.address==br_tick_pc) {
            if(!br_phase_tick) br_phase_tick=runner.cycles;
            else if(br_phase_render && !br_phase_next) br_phase_next=runner.cycles;
        }
        if(cycle->bus.address==br_render_pc && br_phase_tick && !br_phase_render) br_phase_render=runner.cycles;
        if(cycle->bus.address==br_wait_pc && br_phase_render && !br_phase_wait) br_phase_wait=runner.cycles;
    }
    if(cycle->bus.address==br_wait_pc) br_wait_seen=1;
    if(br_motion_record && cycle->bus.address==br_tick_pc) {
        unsigned int now=BR_VALUE(paddle),delta=now>br_motion_last?now-br_motion_last:br_motion_last-now;
        if(delta>br_motion_max) br_motion_max=delta;
        br_motion_last=now;++br_motion_samples;
    }
}
static void br_at_wait(void) {
    uint64_t started=runner.cycles;br_wait_seen=0;runner.trace=br_trace;
    while(!br_wait_seen && runner.cycles-started<UINT64_C(50000000)) cycles(1);
    runner.trace=NULL;CHECK(br_wait_seen);
}
static void br_put(unsigned int offset,unsigned int value,unsigned char wide) {
    CHECK(!machine->mmu.bank_enabled);
    machine->ram[br_address+offset]=(uint8_t)value;
    if(wide) machine->ram[br_address+offset+1]=(uint8_t)(value>>8);
    CHECK(br_field(offset,wide)==(wide?value:value&255));
}
#define BR_PUT(field,value) br_put((unsigned int)offsetof(br_model,field),(uint16_t)(value),sizeof(((br_model*)0)->field)==2)
static void br_contact_profile(const char* cpu,unsigned char brick) {
    unsigned int frames;uint64_t started,first;
    br_at_wait();
    BR_PUT(mode,BR_PLAY);BR_PUT(x,(brick?26:12)*16);BR_PUT(y,(brick?36:150)*16);
    BR_PUT(dx,brick?0:-40);BR_PUT(dy,brick?40:-4);
    if(brick){BR_PUT(score,0);br_put((unsigned int)offsetof(br_model,bricks),1,0);}
    machine->vera.vram[0x10000+8*160+4]=0xAB; /* Static SCORE label: never dirty on a contact. */
    br_phase_tick=br_phase_render=br_phase_wait=br_phase_next=0;br_profile_record=1;runner.trace=br_trace;
    frames=BR_VALUE(frames);started=runner.cycles;
    while(BR_VALUE(frames)==frames && runner.cycles-started<UINT64_C(50000000)) cycles(1000);
    CHECK(BR_VALUE(frames)!=frames);first=runner.cycles;frames=BR_VALUE(frames);
    while(BR_VALUE(frames)==frames && runner.cycles-first<UINT64_C(50000000)) cycles(1000);
    CHECK(BR_VALUE(frames)!=frames);
    runner.trace=NULL;br_profile_record=0;
    CHECK(br_phase_tick && br_phase_render && br_phase_wait && br_phase_next);
    printf("CONTACT cpu=%s kind=%s cycles=%llu static_label=%u\n",cpu,brick?"brick":"wall",
        (unsigned long long)(runner.cycles-first),machine->vera.vram[0x10000+8*160+4]==0xAB);
    printf("PHASE core=%llu paint=%llu wait=%llu\n",(unsigned long long)(br_phase_render-br_phase_tick),
        (unsigned long long)(br_phase_wait-br_phase_render),(unsigned long long)(br_phase_next-br_phase_wait));
    if(!getenv("JRE8BOS_BRICKRUN_BASELINE")) {
        CHECK(machine->vera.vram[0x10000+8*160+4]==0xAB);
        CHECK(runner.cycles-first<UINT64_C(220000));
    }
    if(brick) { CHECK(BR_VALUE(score)==10);glyph(10,1,'1',15,1); }
}
static void br_stream_profile(const char* cpu,unsigned int rate) {
    unsigned int i=0,frames,pending=0,paddle;uint64_t started,next;
    br_at_wait();BR_PUT(mode,BR_PLAY);BR_PUT(x,160*16);BR_PUT(y,150*16);BR_PUT(dx,20);BR_PUT(dy,-8);
    paddle=BR_VALUE(paddle);frames=BR_VALUE(frames);started=runner.cycles;next=started;
    /* Model the installed firmware's relative-motion accumulator in this
     * fixture, not in the emulator: unserved counts merge, never disappear.
     * Do not rewrite a packet already latched for transmission. */
    while(runner.cycles-started<10000000) {
        if(i<rate && runner.cycles>=next) {++pending;++i;next=started+((uint64_t)i*10000000)/rate;}
        if(pending && !machine->gpio.input_count && !(machine->gpio.ppi[0].latch[1]&0x10)) {
            CHECK(pending<=127);adapter(0x30,5,(uint8_t)pending,0);pending=0;
        }
        cycles(1000);
    }
    frames=(BR_VALUE(frames)-frames)&65535;
    printf("MOUSE_STREAM cpu=%s rate=%u reports=%u cycles=%llu frames=%u queued=%u\n",cpu,rate,i,
        (unsigned long long)(runner.cycles-started),frames,machine->gpio.input_count);
    CHECK(i==rate);
    if(!getenv("JRE8BOS_BRICKRUN_BASELINE")) CHECK(frames>=55 && frames<=61);
    next=runner.cycles+5000000;
    while(runner.cycles<next && (pending || machine->gpio.input_count || (machine->gpio.ppi[0].latch[1]&0x10))) {
        if(pending && !machine->gpio.input_count && !(machine->gpio.ppi[0].latch[1]&0x10)) {
            adapter(0x30,5,(uint8_t)pending,0);pending=0;
        }
        cycles(1000);
    }
    cycles(500000);CHECK(!pending && !machine->gpio.input_count);CHECK(BR_VALUE(paddle)==paddle+rate/4);
}
static void br_label(unsigned int x,unsigned int y,unsigned char c,unsigned char color) {
    uint64_t started=runner.cycles;
    while(!glyph_matches(x,y,c,color,1) && runner.cycles-started<UINT64_C(500000000)) cycles(50000);
    if(!glyph_matches(x,y,c,color,1)){fprintf(stderr,"BRICKRUN label failure x=%u y=%u char=%c frames=%u mode=%u\n",x,y,c,BR_VALUE(frames),BR_VALUE(mode));frame("output/tests/brickrun-failure.bmp");}
    CHECK(glyph_matches(x,y,c,color,1));cycles(500000);
}
static void br_wait_frames(unsigned int previous) {
    uint64_t started=runner.cycles;
    while(BR_VALUE(frames)==previous && runner.cycles-started<UINT64_C(50000000)) cycles(50000);
    CHECK(BR_VALUE(frames)>previous);
}
static void br_wait_board(void) {
    uint64_t started=runner.cycles;
    while(machine->vera.vram[0x1fc26]!=12 && runner.cycles-started<UINT64_C(100000000)) cycles(50000);
    CHECK(machine->vera.vram[0x1fc26]==12);
}
#include "budget.inc"
static void test_brickrun(const char* cpu,unsigned char profile_only) {
    const char* map_path=getenv("JRE8BOS_BRICKRUN_MAP");char path[128];
    unsigned int offset,paddle,frames,i;unsigned char cursor[2];
    CHECK(map_path);br_address=br_symbol(map_path,"_br_game");
    br_tick_pc=br_symbol(map_path,"_br_tick");br_wait_pc=br_symbol(map_path,"_app_frame_next");
    br_render_pc=br_symbol(map_path,"_br_view_update");
    memcpy(cursor,machine->vera.vram+0x1fc08,2);
    offset=command("GAMES/BRICKRUN\r","BRICKRUN:");br_label(22,28,'N',12);
    if(profile_only==2) {br_budget_suite(cpu,map_path);return;}
    if(profile_only) {
        adapter(0x12,0,' ',0);br_wait_board();
        br_contact_profile(cpu,0);
        adapter(0x12,0,'m',0);br_label(12,29,'F',12);
        br_contact_profile(cpu,0);br_contact_profile(cpu,1);
        br_stream_profile(cpu,80);br_stream_profile(cpu,100);
        send_byte(3);wait(offset,"A:\\>");return;
    }
    /* Hover/selection/mute must preserve the menu background and cursor. */
    machine->vera.vram[0x10000+200*160+8]=0xAB;
    adapter(0x30,5,0,24);cycles(1000000);
    CHECK(machine->vera.vram[0x1fc04]==72 && !machine->vera.vram[0x1fc05]);
    CHECK(machine->vera.vram[0x1fc06]==12);
    CHECK((((unsigned int)machine->vera.vram[0x1fc01]<<8)|machine->vera.vram[0x1fc00])==0xE88);
    adapter(0x30,5,0,232);cycles(1000000);
    CHECK(machine->vera.vram[0x1fc04]==96 && !machine->vera.vram[0x1fc05]);
    CHECK(machine->vera.vram[0x1fc06]==12 && machine->vera.vram[0x10000+200*160+8]==0xAB);
    adapter(0x10,0,0x72,1);cycles(2000000);glyph(11,14,'>',14,1);
    adapter(0x11,0,0x72,1);cycles(500000);
    adapter(0x10,0,0x75,1);cycles(2000000);glyph(11,11,'>',14,1);
    adapter(0x11,0,0x75,1);cycles(500000);
    adapter(0x12,0,'m',0);cycles(1000000);CHECK(machine->vera.vram[0x10000+200*160+8]==0xAB);
    adapter(0x12,0,'m',0);cycles(1000000);CHECK(machine->vera.vram[0x10000+200*160+8]==0xAB);
    machine->vera.vram[0x10000+200*160+8]=0x11;
    snprintf(path,sizeof path,"output/tests/brickrun-title-%s.bmp",cpu);frame(path);
    adapter(0x12,0,'s',0);cycles(1000000);adapter(0x12,0,' ',0);br_label(3,9,'B',14);
    adapter(0x12,0,' ',0);br_label(22,28,'N',12);
    /* Enter play with the menu pointer active: the final menu iteration must
     * not replace the newly initialized ball image with the arrow. */
    adapter(0x30,5,1,0);cycles(1000000);
    CHECK(machine->vera.vram[0x1fc00]==0x88 && machine->vera.vram[0x1fc01]==0x0E);
    adapter(0x31,5,1,0);adapter(0x31,5,0,0);
    br_label(5,28,'E',14);br_wait_board();CHECK(BR_VALUE(lives)==3 && BR_VALUE(mode)==BR_SERVE);
    snprintf(path,sizeof path,"output/tests/brickrun-serve-%s.bmp",cpu);frame(path);
    br_label(33,29,'1',12);
    CHECK(machine->vera.vram[0x1fc00]==0x80 && machine->vera.vram[0x1fc01]==0x0E);
    machine->vera.vram[0x10000+200*160+8]=0xAB;
    for(i=0;i<5;++i) {adapter(0x12,0,']',0);cycles(500000);}
    glyph(33,29,'4',12,1);
    for(i=0;i<5;++i) {adapter(0x12,0,'[',0);cycles(500000);}
    glyph(33,29,'1',12,1);CHECK(machine->vera.vram[0x10000+200*160+8]==0xAB);
    machine->vera.vram[0x10000+200*160+8]=0x11;
    adapter(0x10,0,0x23,0);cycles(2000000);CHECK(BR_VALUE(paddle)>160);
    adapter(0x11,0,0x23,0);cycles(500000);paddle=BR_VALUE(paddle);cycles(1000000);CHECK(BR_VALUE(paddle)==paddle);
    send_byte('a');cycles(1000000);CHECK(BR_VALUE(paddle)<paddle);paddle=BR_VALUE(paddle);
    adapter(0x30,5,236,0);cycles(1000000);CHECK(BR_VALUE(paddle)<paddle);paddle=BR_VALUE(paddle);
    adapter(0x20,1,0x80,0);cycles(1000000);CHECK(BR_VALUE(paddle)>paddle);
    adapter(0x20,1,0,0);cycles(500000);
    paddle=BR_VALUE(paddle);br_motion_last=paddle;br_motion_max=br_motion_samples=0;br_motion_record=1;runner.trace=br_trace;
    for(i=0;i<8;++i) adapter(0x30,5,248,0);
    cycles(2000000);CHECK(BR_VALUE(paddle)==paddle-16);
    for(i=0;i<8;++i) adapter(0x30,5,8,0);
    cycles(2000000);br_motion_record=0;runner.trace=NULL;
    CHECK(BR_VALUE(paddle)==paddle && br_motion_samples && br_motion_max<=BR_MOUSE_STEP);
    adapter(0x12,0,' ',0);cycles(1000000);CHECK(BR_VALUE(mode)==BR_PLAY);
    frames=BR_VALUE(frames);cycles(10000000);frames=(BR_VALUE(frames)-frames)&65535;
    printf("BRICKRUN %s frames/simulated-second=%u\n",cpu,frames);CHECK(frames>=55 && frames<=61);
    snprintf(path,sizeof path,"output/tests/brickrun-play-%s.bmp",cpu);frame(path);
    adapter(0x12,0,'p',0);br_label(21,8,'D',14);frames=BR_VALUE(frames);cycles(1000000);CHECK(BR_VALUE(frames)==frames);
    adapter(0x12,0,'p',0);br_label(5,1,'E',14);br_wait_frames(frames);
    adapter(0x7f,0,1,0);br_label(21,8,'D',14);frames=BR_VALUE(frames);cycles(1000000);CHECK(BR_VALUE(frames)==frames);
    adapter(0x31,5,2,0);adapter(0x31,5,0,0);br_label(5,1,'E',14);
    /* Restart from pause and launch using mouse, then exercise SNES pause. */
    adapter(0x12,0,'p',0);br_label(21,8,'D',14);
    adapter(0x12,0,'s',0);cycles(1000000);adapter(0x12,0,' ',0);br_wait_board();
    CHECK(BR_VALUE(mode)==BR_SERVE && BR_VALUE(lives)==3 && !BR_VALUE(score));
    adapter(0x31,5,1,0);adapter(0x31,5,0,0);cycles(1000000);CHECK(BR_VALUE(mode)==BR_PLAY);
    adapter(0x20,1,8,0);br_label(21,8,'D',14);adapter(0x20,1,0,0);
    frames=BR_VALUE(frames);adapter(0x20,1,8,0);adapter(0x20,1,0,0);br_wait_frames(frames);
    machine->vera.vram[0x10000+200*160+8]=0xAB;
    adapter(0x12,0,'m',0);br_label(12,29,'F',12);CHECK(machine->vera.vram[0x10000+200*160+8]==0xAB);
    for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
    adapter(0x12,0,'q',0);br_label(25,8,'?',14);
    adapter(0x12,0,'s',0);cycles(1000000);adapter(0x12,0,' ',0);wait(offset,"A:\\>");
    CHECK(strstr(serial+offset,"returned to text console") && machine->vera.regs[13]==0x60);
    for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
    CHECK(!memcmp(cursor,machine->vera.vram+0x1fc08,2));
    offset=command("GAMES/BRICKRUN\r","BRICKRUN:");send_byte(3);wait(offset,"A:\\>");CHECK(machine->vera.regs[13]==0x60);
    offset=command("GAMES/BRICKRUN\r","BRICKRUN:");br_label(22,28,'N',12);send_byte(3);wait(offset,"A:\\>");
    for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
    CHECK(machine->vera.regs[13]==0x60 && !machine->mmu.bank_enabled);
}
