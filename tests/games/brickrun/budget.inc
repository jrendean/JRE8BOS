#include "../../../src/apps/games/brickrun/levels.h"
/* Host-only attribution of uninstrumented shipping COMs. Reuse prof_symbol /
 * prof_return from the shared guest profiler, including CPU stack conventions.
 * One sample spans frame-wait entry to its next entry. Nested watched calls
 * have exclusive costs; OTHER keeps main-loop/glue work visible. */
enum {BR_COST_OTHER,BR_COST_INPUT,BR_COST_MODEL,BR_COST_PAINT,BR_COST_AUDIO,
      BR_COST_WAIT,BR_COST_SCENE,BR_COST_COUNT};
static struct {uint16_t pc;unsigned char kind;} br_watch[24];
static struct {uint16_t ret;unsigned char kind;} br_scope[12];
static unsigned int br_watches,br_depth;
static unsigned char br_cost_active,br_cost_sync;
static uint64_t br_cost[BR_COST_COUNT],br_cost_start,br_cost_last,br_cost_end;
static unsigned char br_original[offsetof(br_model,dirty)+5];
static void br_watch_add(const char* map,const char* name,unsigned char kind) {
    unsigned int at=prof_symbol(map,name);CHECK(at && br_watches<24);
    br_watch[br_watches].pc=(uint16_t)at;br_watch[br_watches++].kind=kind;
}
static void br_cost_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    unsigned int i;uint16_t pc;
    (void)context;CHECK(result==EMU_OK);
    inspect_trace(context,cycle,result);
    if(!br_cost_active) return;
    br_cost[br_depth?br_scope[br_depth-1].kind:BR_COST_OTHER]+=runner.cycles-br_cost_last;
    br_cost_last=runner.cycles;
    if(cycle->active && cycle->sync && !br_cost_sync && cycle->bus.space==EMU_MEMORY && cycle->bus.direction==EMU_READ) {
        pc=(uint16_t)cycle->bus.address;
        if(pc==br_wait_pc) {br_cost_end=runner.cycles;br_cost_active=0;return;}
        while(br_depth && br_scope[br_depth-1].ret==pc) --br_depth;
        for(i=0;i<br_watches;++i) if(pc==br_watch[i].pc) {
            CHECK(br_depth<12);br_scope[br_depth].ret=prof_return();
            br_scope[br_depth++].kind=br_watch[i].kind;break;
        }
    }
    br_cost_sync=(unsigned char)cycle->sync;
}
static uint32_t br_digest(const unsigned char* bytes,unsigned int n) {
    uint32_t hash=2166136261u;
    while(n--) {hash^=*bytes++;hash*=16777619u;}
    return hash;
}
static void br_prepare(unsigned int score) {
    br_at_wait();memcpy(machine->ram+br_address,br_original,sizeof br_original);
    BR_PUT(mode,BR_PLAY);BR_PUT(frames,0);BR_PUT(x,160*16);BR_PUT(y,150*16);
    BR_PUT(dx,20);BR_PUT(dy,-8);BR_PUT(score,score);
    memset(machine->ram+br_address+offsetof(br_model,dirty),0,5);
}
static void br_cost_sample(const char* cpu,const char* name) {
    unsigned int i;uint64_t sum=0,limit;
    memset(br_cost,0,sizeof br_cost);br_depth=1;
    br_scope[0].ret=prof_return();br_scope[0].kind=BR_COST_WAIT;
    br_cost_sync=1;br_cost_start=br_cost_last=runner.cycles;br_cost_active=1;
    runner.trace=br_cost_trace;limit=runner.cycles+100000000;
    while(br_cost_active && runner.cycles<limit) cycles(100);
    runner.trace=NULL;CHECK(!br_cost_active);
    for(i=0;i<BR_COST_COUNT;++i) sum+=br_cost[i];
    CHECK(sum==br_cost_end-br_cost_start);
    if(!name) return; /* Prime numeric/sprite caches without printing a sample. */
    printf("BR_BUDGET,%s,%s,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%08X,%08X\n",
        cpu,name,(unsigned long long)sum,
        (unsigned long long)br_cost[BR_COST_INPUT],(unsigned long long)br_cost[BR_COST_MODEL],
        (unsigned long long)br_cost[BR_COST_PAINT],(unsigned long long)br_cost[BR_COST_AUDIO],
        (unsigned long long)br_cost[BR_COST_WAIT],(unsigned long long)br_cost[BR_COST_SCENE],
        (unsigned long long)br_cost[BR_COST_OTHER],
        br_digest(machine->ram+br_address,sizeof br_original),br_digest(machine->vera.vram+0x10000,38400));
    fflush(stdout);
}
static void br_prime(const char* cpu,unsigned int score) {
    br_prepare(score);br_cost_sample(cpu,NULL);
}
static void br_hit_setup(unsigned char cell,unsigned char health,unsigned int score) {
    br_prepare(score);
    BR_PUT(x,(BR_BRICK_X+(cell%BR_COLS)*BR_BRICK_DX+18)*16);
    BR_PUT(y,(BR_BRICK_Y+(cell/BR_COLS)*BR_BRICK_DY-BR_RADIUS-1)*16);
    BR_PUT(dx,0);BR_PUT(dy,52);
    memset(machine->ram+br_address+offsetof(br_model,bricks),0,BR_CELLS);
    br_put((unsigned int)offsetof(br_model,bricks)+cell,health,0);
    br_put((unsigned int)offsetof(br_model,bricks)+(cell+20)%BR_CELLS,1,0);
    BR_PUT(remaining,2);
}
static void br_burst(void) {
    unsigned int i;uint64_t frame;
    for(i=0;i<4;++i) adapter(0x30,5,(uint8_t)(i&1?255:1),0);
    /* Worst wait phase: a fresh video period, rather than a pending deadline
     * which permits only the single post-wait input checkpoint. Advance the
     * real device clock with the CPU stalled; no emulator timing changes. */
    frame=machine->vera.frames;runner.inputs.stall=true;
    while(machine->vera.frames==frame) cycles(100);
    runner.inputs.stall=false;machine->vera.regs[7]&=(unsigned char)~1;
}
static void br_settle(void) {
    uint64_t limit=runner.cycles+5000000;
    /* Two balanced reports consumed, two retained. Check the actual queue,
     * independent of the compiler's cost per transaction. */
    CHECK(machine->gpio.input_count==2);
    while((machine->gpio.input_count || machine->gpio.active) && runner.cycles<limit) cycles(1000);
    CHECK(!machine->gpio.input_count && !machine->gpio.active);br_at_wait();
}
/* Check packed rails, gaps and every brick pixel on each freshly served board.
 * Force only the last contact of each layout here. The independent stress
 * fixture plays all five via normal paddle movement without state injection. */
static void br_layouts(const char* cpu) {
    unsigned int level,x,y,cell,health,color,packed;
    char path[128];
    for(level=1;level<=5;++level) {
        /* The last HUD line may still be in the previous scanout. Keep
         * the ball on serve for two complete video periods before capture. */
        cycles(400000);
        CHECK(BR_VALUE(level)==level && BR_VALUE(mode)==BR_SERVE);
        for(y=21;y<224;++y) for(x=4;x<316;++x) {
            if(y>=24 && x>=8 && x<312) continue; /* Playfield checked below. */
            color=1;
            if(y<24) {
                if(x>=8 && x<312) color=3;
            } else if((x>=5 && x<8) || (x>=312 && x<315)) color=3;
            packed=machine->vera.vram[0x10000+y*160+x/2];
            CHECK(((x&1)?packed&15:packed>>4)==color);
        }
        for(cell=0;cell<BR_CELLS;++cell) {
            health=br_levels[level-1][cell];
            CHECK(br_field((unsigned int)offsetof(br_model,bricks)+cell,0)==health);
            for(y=0;y<BR_BRICK_H;++y) for(x=0;x<BR_BRICK_W;x+=2) {
                color=health==3?13:health==2?14:8+cell/BR_COLS;
                if(!health) color=1;
                else if(!y) color=15;
                else if(y==BR_BRICK_H-1) color=2;
                packed=machine->vera.vram[0x10000+(BR_BRICK_Y+cell/BR_COLS*BR_BRICK_DY+y)*160+
                                         (BR_BRICK_X+cell%BR_COLS*BR_BRICK_DX+x)/2];
                CHECK(packed==color*17);
            }
        }
        snprintf(path,sizeof path,"output/tests/brickrun-board-%s-%u.bmp",cpu,level);
        frame(path);
        br_hit_setup(0,1,0);
        br_put((unsigned int)offsetof(br_model,bricks)+20,0,0);
        BR_PUT(level,level);BR_PUT(remaining,1);
        br_cost_sample(cpu,NULL);
    }
    CHECK(BR_VALUE(mode)==BR_WON);
    printf("PASS: %s five board layouts, rail edges and final contacts\n",cpu);
}
static void br_budget_suite(const char* cpu,const char* map) {
    char system_map[512],name[32];unsigned int offset,i,frames;
    emu_cpu_state state=emu_cpu_inspect(runner.cpu);
    const char* resident=getenv("JRE8BOS_BRICKRUN_SYSTEM_MAP");
    if(!resident) {snprintf(system_map,sizeof system_map,"output/%s/%s.map",cpu,
                          !strcmp(cpu,"6502")?"sys":"system");resident=system_map;}
    br_watches=0;
    stack_enabled=stack_active=1;stack_return_pc=0;
    stack_soft_min=0x7f00;stack_hardware_min=stack_entry_hardware=state.s;
    stack_z80_min=stack_entry_z80=state.sp;
    br_watch_add(resident,"_sys_input_poll_event",BR_COST_INPUT);
    br_watch_add(map,"_app_input_apply",BR_COST_INPUT);
    br_watch_add(map,"_app_input_actions",BR_COST_INPUT);
    br_watch_add(map,"_app_input_begin_frame",BR_COST_INPUT);
    br_watch_add(map,"_br_tick",BR_COST_MODEL);br_watch_add(map,"_br_move",BR_COST_MODEL);
    br_watch_add(map,"_br_view_update",BR_COST_PAINT);
    br_watch_add(map,"_br_view_mute",BR_COST_PAINT);
    br_watch_add(map,"_br_view_sensitivity",BR_COST_PAINT);
    br_watch_add(map,"_app_psg_effect_tick",BR_COST_AUDIO);
    br_watch_add(map,"_app_psg_effect_start",BR_COST_AUDIO);
    br_watch_add(map,"_app_psg_effect_stop",BR_COST_AUDIO);
    br_watch_add(map,"_br_view_board",BR_COST_SCENE);br_watch_add(map,"_br_view_menu",BR_COST_SCENE);
    offset=used;adapter(0x12,0,' ',0);br_wait_board();br_at_wait();
    memcpy(br_original,machine->ram+br_address,sizeof br_original);
    br_prime(cpu,0);br_prepare(0);br_cost_sample(cpu,"flight");
    br_prepare(0);BR_PUT(x,12*16);BR_PUT(dx,-40);br_cost_sample(cpu,"wall");
    for(i=0;i<BR_CELLS;++i) {
        br_prime(cpu,0);br_hit_setup((unsigned char)i,1,0);
        snprintf(name,sizeof name,"brick-%02u",i);br_cost_sample(cpu,name);
        CHECK(BR_VALUE(score)==10);
        /* Independent geometric oracle: removed brick interior is background. */
        CHECK(machine->vera.vram[0x10000+(BR_BRICK_Y+(i/BR_COLS)*BR_BRICK_DY+4)*160+
              (BR_BRICK_X+(i%BR_COLS)*BR_BRICK_DX+18)/2]==0x11);
    }
    br_prime(cpu,990);br_hit_setup(0,2,990);br_cost_sample(cpu,"carry-health");
    CHECK(BR_VALUE(score)==1000);
    /* Defensive five-digit carry exceeds the five-level score ceiling (2460).
     * Keep it visible, but do not call it a reachable gameplay worst case. */
    br_prime(cpu,9990);br_hit_setup(0,2,9990);br_cost_sample(cpu,"defensive-carry");
    CHECK(BR_VALUE(score)==10000);
    br_prime(cpu,990);br_hit_setup(0,2,990);
    br_burst();
    br_cost_sample(cpu,"burst-carry");CHECK(BR_VALUE(score)==1000);
    br_settle();
    br_prime(cpu,990);br_hit_setup(0,3,990);
    BR_PUT(y,52*16);br_put((unsigned int)offsetof(br_model,bricks)+8,3,0);
    BR_PUT(remaining,3);
    br_burst();
    br_cost_sample(cpu,"burst-gap");
    CHECK(machine->ram[br_address+offsetof(br_model,dirty)] &&
          machine->ram[br_address+offsetof(br_model,dirty)+1]);
    br_settle();
    br_prepare(0);BR_PUT(y,(BR_PADDLE_Y-BR_RADIUS-1)*16);BR_PUT(dy,52);br_cost_sample(cpu,"paddle");
    br_prepare(0);
    br_burst();
    br_cost_sample(cpu,"input-burst");
    br_settle();
    /* Forced CPU stall leaves the real VERA clock running. Its one-bit VSYNC
     * latch retains a single deadline; the game must not run a catch-up storm. */
    br_prepare(0);frames=BR_VALUE(frames);runner.inputs.stall=true;cycles(600000);
    runner.inputs.stall=false;CHECK(BR_VALUE(frames)==frames);br_at_wait();
    CHECK(BR_VALUE(frames)==(unsigned int)(frames+1));
    printf("BR_OVERLOAD,%s,stall_cycles=600000,recovery_steps=1\n",cpu);fflush(stdout);
    br_prepare(0);BR_PUT(y,244*16);BR_PUT(dy,52);br_cost_sample(cpu,"life");CHECK(BR_VALUE(lives)==2);
    br_hit_setup(0,1,0);br_put((unsigned int)offsetof(br_model,bricks)+20,0,0);
    BR_PUT(remaining,1);br_cost_sample(cpu,"level");CHECK(BR_VALUE(level)==2);
    br_prepare(0);BR_PUT(lives,1);BR_PUT(y,244*16);BR_PUT(dy,52);br_cost_sample(cpu,"game-over");
    CHECK(BR_VALUE(mode)==BR_LOST);
    CHECK(glyph_matches(12,8,'G',14,1));
    adapter(0x12,0,' ',0);br_wait_board();br_at_wait();
    CHECK(BR_VALUE(mode)==BR_SERVE && BR_VALUE(level)==1 &&
          BR_VALUE(lives)==3 && BR_VALUE(score)==0);
    br_hit_setup(0,1,0);br_put((unsigned int)offsetof(br_model,bricks)+20,0,0);
    BR_PUT(level,5);BR_PUT(remaining,1);br_cost_sample(cpu,"victory");
    CHECK(BR_VALUE(mode)==BR_WON);
    CHECK(glyph_matches(12,8,'F',14,1));
    adapter(0x12,0,' ',0);br_wait_board();br_at_wait();
    CHECK(BR_VALUE(mode)==BR_SERVE && BR_VALUE(level)==1 &&
          BR_VALUE(lives)==3 && BR_VALUE(score)==0);
    br_layouts(cpu);
    stack_report();stack_enabled=stack_active=0;
    send_byte(3);offset=used;wait(offset,"A:\\>");
    CHECK(!machine->mmu.bank_enabled && !strstr(serial,"video timeout/setup failed"));
    for(i=0;i<64;++i) CHECK(!machine->vera.vram[0x1f9c0+i]);
}
