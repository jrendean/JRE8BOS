/* Read-only call scopes adapted from tests/basic/profile.h. Costs are
 * exclusive: nested helpers are charged to their own bucket. */
static const char* cost_names[]={"other","rays","q8","transfer","address","game","input","text","wait","memory","projection","foreground","wall","prepare","reciprocal","height"};
static struct {unsigned pc,kind;} cost_watch[23];
static struct {unsigned ret,kind;} cost_scope[32];
static uint64_t cost_cycles[16];
static unsigned cost_step_pc,cost_cast_pc,cost_steps,cost_casts,cost_current_steps,cost_max_steps;
static unsigned cost_count,cost_depth,cost_sync;
static unsigned cost_return(void) {
    emu_cpu_state s=emu_cpu_inspect(runner.cpu);unsigned at;
    if(machine->board->id==EMU_6502) {
        at=0x100|((s.s+1)&255);
        return (machine->ram[at]+256u*machine->ram[0x100|((s.s+2)&255)]+1)&65535;
    }
    return peek(s.sp);
}
static void cost_trace(const emu_cpu_cycle* c) {
    unsigned i,pc;
    if(c->sync && !cost_sync && c->active && c->bus.direction==EMU_READ) {
        pc=c->bus.address;
        if(pc==cost_cast_pc) {++cost_casts;cost_current_steps=0;}
        if(cost_step_pc && pc==cost_step_pc) {++cost_steps;if(++cost_current_steps>cost_max_steps) cost_max_steps=cost_current_steps;}
        while(cost_depth && cost_scope[cost_depth-1].ret==pc) --cost_depth;
        for(i=0;i<cost_count;++i) if(cost_watch[i].pc==pc) {
            CHECK(cost_depth<32);cost_scope[cost_depth].ret=cost_return();
            cost_scope[cost_depth++].kind=cost_watch[i].kind;break;
        }
    }
    cost_sync=(unsigned)c->sync;
    ++cost_cycles[cost_depth?cost_scope[cost_depth-1].kind:0];
}
static void cost_begin(const char* map) {
    static const char* names[]={"_rc_ray","_rc_cast","_rc_q8","_app_platform_vera_write_span","_app_vera_set_vram_addr","_rc_game_tick","_rc_poll","_app_bitmap_text","_rc_wait_video","_memset","_rc_project","_rc_foreground_build","_rc_wall_build","_rc_column_pair_span","_rc_column_write","_rc_prepare_foreground","_rc_reciprocal","_rc_wall_height","_rc_column_pair_rows","_rc_column_write_rows","_rc_ray_begin","_rc_ray_ready","_rc_wall_cached_build"};
    static const unsigned kinds[]={1,1,2,3,4,5,6,7,8,9,10,11,12,3,4,13,14,15,3,4,1,1,12};
    unsigned i,pc;const char* slash=strrchr(map,'/');char engine[1024];
    if(!slash) slash=strrchr(map,'\\');CHECK(slash);
    snprintf(engine,sizeof engine,"%.*s/raycast-build/RAYENG.map",(int)(slash-map),map);
    cost_count=cost_depth=cost_sync=0;memset(cost_cycles,0,sizeof cost_cycles);
    cost_step_pc=symbol_find(map,"_rc_cast_step");cost_cast_pc=symbol_find(map,"_rc_cast");
    cost_steps=cost_casts=cost_current_steps=cost_max_steps=0;
    for(i=0;i<sizeof names/sizeof names[0];++i) {
        const char* name=i==9 && machine->board->id==EMU_Z80?"_memset_callee":names[i];
        pc=symbol_find(map,name);if(!pc) pc=symbol_find(engine,name);
        if(!pc) continue; /* C-only helper may have been eliminated. */
        cost_watch[cost_count].pc=pc;cost_watch[cost_count++].kind=kinds[i];
    }
    cost_active=1;
}
static void cost_report(const char* cpu) {
    unsigned i;cost_active=0;
    for(i=0;i<16;++i) printf("COST cpu=%s kind=%s cycles=%llu\n",cpu,cost_names[i],(unsigned long long)cost_cycles[i]);
    printf("TRAVERSAL cpu=%s available=%u casts=%u steps=%u max_steps=%u\n",cpu,cost_step_pc!=0,cost_casts,cost_steps,cost_max_steps);
}
