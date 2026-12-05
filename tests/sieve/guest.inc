/* Existing runner/device models only. Observe guest markers and checkpoints;
 * compare counted VSYNC edges to the device's independent frame total. */
static unsigned int sieve_active_address,sieve_frames_address,sieve_checkpoint_address,sieve_main_address;
static unsigned char sieve_armed;
static unsigned char sieve_was_active,sieve_sync;
static uint64_t sieve_started,sieve_frame_start,sieve_last_poll,sieve_max_gap;
static unsigned int sieve_completed;
static void sieve_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    unsigned char active=machine->ram[sieve_active_address];
    (void)context;(void)result;
    if(cycle->sync && cycle->bus.address==sieve_main_address) sieve_armed=1;
    if(!sieve_armed) return; /* Ignore RAM left by the previously loaded COM. */
    if(active && !sieve_was_active) {
        sieve_started=runner.cycles;sieve_frame_start=machine->vera.frames;
        sieve_last_poll=runner.cycles;sieve_max_gap=0;
    }
    if(active && cycle->sync && !sieve_sync && cycle->bus.address==sieve_checkpoint_address) {
        uint64_t gap=runner.cycles-sieve_last_poll;
        if(gap>sieve_max_gap) sieve_max_gap=gap;
        CHECK(sieve_max_gap*UINT64_C(1000000000)/
            (getenv("JRE8BOS_SIEVE_HZ")?strtoull(getenv("JRE8BOS_SIEVE_HZ"),NULL,10):10000000)<UINT64_C(16800000));
        sieve_last_poll=runner.cycles;
    }
    if(!active && sieve_was_active) {
        uint64_t actual=machine->vera.frames-sieve_frame_start,gap=runner.cycles-sieve_last_poll;
        unsigned int counted=machine->ram[sieve_frames_address]+256u*machine->ram[sieve_frames_address+1];
        if(gap>sieve_max_gap) sieve_max_gap=gap;
        printf("SIEVE_MEASURE run=%u cycles=%llu frames=%u device_frames=%llu max_poll_gap_cycles=%llu\n",
            ++sieve_completed,(unsigned long long)(runner.cycles-sieve_started),counted,
            (unsigned long long)actual,(unsigned long long)sieve_max_gap);
        CHECK(actual==counted || actual+1==counted || actual==counted+1);
    }
    sieve_sync=(unsigned char)cycle->sync;sieve_was_active=active;
}
static void test_sieve(const char* cpu) {
    char map[128];unsigned int offset,i;unsigned char mcr=machine->uart.mcr;
    if(getenv("JRE8BOS_SIEVE_MAP")) snprintf(map,sizeof map,"%s",getenv("JRE8BOS_SIEVE_MAP"));
    else snprintf(map,sizeof map,"output/%s/SIEVE.map",cpu);
    sieve_active_address=prof_symbol(map,"_app_sieve_active");
    sieve_frames_address=prof_symbol(map,"_app_sieve_frames");
    sieve_checkpoint_address=prof_symbol(map,"_app_sieve_checkpoint");
    sieve_main_address=prof_symbol(map,"_transient_main");
    CHECK(sieve_active_address && sieve_frames_address && sieve_checkpoint_address && sieve_main_address);
    for(i=0;i<2;++i) {
        unsigned int rows=0;const char* p;
        sieve_completed=0;sieve_armed=sieve_was_active=sieve_sync=0;runner.trace=sieve_trace;
        offset=command("SIEVE\r","A:\\>");runner.trace=NULL;
        CHECK(sieve_completed==4 && !strstr(serial+offset,"FAIL"));
        for(p=serial+offset;(p=strstr(p,"primes=1028 frames="))!=NULL;++p) ++rows;
        CHECK(rows==4 && machine->uart.mcr==mcr && !machine->mmu.bank_enabled);
        printf("SIEVE_OUTPUT cpu=%s cached_run=%u\n%s",cpu,i,serial+offset);
    }
    offset=command("SIEVE 0\r","A:\\>");CHECK(strstr(serial+offset,"Usage:"));
    offset=command("SIEVE 257\r","A:\\>");CHECK(strstr(serial+offset,"Usage:"));
    /* Halt the existing raster clock temporarily; no emulator behavior change.
     * A partial frame count must not be reported as a successful benchmark. */
    offset=command("SIEVE\r","clock=VSYNC");
    while(!machine->ram[sieve_active_address]) cycles(1000);
    machine->vera.raster_next=machine->now+UINT64_C(1000000000000);
    wait(offset,"A:\\>");CHECK(strstr(serial+offset,"SIEVE FAIL"));
    machine->vera.raster_next=machine->now+32000;
    CHECK(machine->uart.mcr==mcr);
    offset=command("SIEVE\r","clock=VSYNC");cycles(500000);send_byte(3);
    wait(offset,"A:\\>");CHECK(strstr(serial+offset,"SIEVE aborted"));
    CHECK(machine->uart.mcr==mcr);
}
