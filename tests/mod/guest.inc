static unsigned int mod_running_address;
static uint64_t mod_bytes,mod_empty_samples;
static uint32_t mod_hash;
static unsigned int mod_nonzero;
static unsigned int mod_pc[3],mod_ret[3];
static uint64_t mod_begin[3],mod_time[3],mod_calls[3];
static void mod_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    const emu_bus_access* bus=&cycle->bus;
    unsigned char pcm=(unsigned char)(machine->board->id==EMU_6502?
        bus->space==EMU_MEMORY && bus->address==0xFE7D:
        bus->space==EMU_IO && (bus->address&255)==0x7D);
    inspect_trace(context,cycle,result);
    if(cycle->sync && cycle->active) {
        unsigned int k;
        for(k=0;k<3;++k) {
            if(bus->address==mod_pc[k]) {mod_ret[k]=prof_return();mod_begin[k]=runner.cycles;}
            else if(mod_ret[k] && bus->address==mod_ret[k]) {mod_time[k]+=runner.cycles-mod_begin[k];++mod_calls[k];mod_ret[k]=0;}
        }
    }
    if(pcm && cycle->active && bus->direction==EMU_WRITE) {
        ++mod_bytes;mod_hash=(mod_hash^bus->data)*16777619u;
        if(bus->data) ++mod_nonzero;
    }
    if(cycle->sync && machine->ram[mod_running_address] && machine->vera.audio.rate && !machine->vera.audio.count) ++mod_empty_samples;
}
static void mod_clean(unsigned char control,const unsigned char* psg) {
    unsigned int offset;
    CHECK(!machine->vera.audio.rate && !machine->vera.audio.count && machine->vera.audio.control==control);
    CHECK(!memcmp(psg,machine->vera.vram+0x1F9C0,64) && !machine->mmu.bank_enabled);
    offset=command("BANK POOL\r","A:\\>");CHECK(!strstr(serial+offset,"used"));
}
static void test_modplay(const char* cpu) {
    const char* map=getenv("JRE8BOS_MODPLAY_MAP");unsigned int offset,i;
    unsigned char psg[64],control=machine->vera.audio.control;uint64_t started;
    CHECK(map);mod_running_address=prof_symbol(map,"_modplay_running");CHECK(mod_running_address);
    mod_pc[0]=prof_symbol(map,"_app_pcm_mix");mod_pc[1]=prof_symbol(map,"_app_resource_read");mod_pc[2]=prof_symbol(map,"_app_mod_tick");
    memcpy(psg,machine->vera.vram+0x1F9C0,64);
    for(i=0;i<2;++i) {
        mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;
        memset(mod_time,0,sizeof mod_time);memset(mod_calls,0,sizeof mod_calls);memset(mod_ret,0,sizeof mod_ret);
        stack_enabled=stack_armed=1;runner.trace=mod_trace;
        offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: playing");
        started=runner.cycles;
        if(i) {cycles(15000000);send_byte(3);}
        wait(offset,"A:\\>");runner.trace=NULL;
        printf("MODPROFILE cpu=%s bytes=%llu mix=%llu/%llu read=%llu/%llu tick=%llu/%llu\n",cpu,(unsigned long long)mod_bytes,
            (unsigned long long)mod_time[0],(unsigned long long)mod_calls[0],(unsigned long long)mod_time[1],(unsigned long long)mod_calls[1],
            (unsigned long long)mod_time[2],(unsigned long long)mod_calls[2]);
        CHECK(!strstr(serial+offset,"underrun") && !strstr(serial+offset,"failed"));
        CHECK(mod_bytes>1024 && mod_nonzero && !mod_empty_samples);
        if(!i) CHECK(mod_bytes==(!strcmp(cpu,"6502")?21972:16479));
        printf("MODPLAY %s %s bytes=%llu hash=%08X empty_observations=%llu cycles=%llu\n",cpu,i?"cancel":"natural",
            (unsigned long long)mod_bytes,(unsigned int)mod_hash,(unsigned long long)mod_empty_samples,(unsigned long long)(runner.cycles-started));
        mod_clean(control,psg);
    }
    offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: loading");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: preparing");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/BADFX.MOD\r","A:\\>");CHECK(strstr(serial+offset,"unsupported"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/SHORT.MOD\r","A:\\>");CHECK(strstr(serial+offset,"truncated"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/ABSENT.MOD\r","A:\\>");CHECK(strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/BIG.MOD\r","A:\\>");CHECK(strstr(serial+offset,"failed") && !strstr(serial+offset,"playing"));mod_clean(control,psg);
    /* Inject a stopped PCM clock/never-low FIFO through existing device state;
     * this is a failure probe, not an emulator behavior change. */
    offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: playing");started=runner.cycles;
    while(!machine->ram[mod_running_address] && runner.cycles-started<100000000) cycles(1000);
    CHECK(machine->ram[mod_running_address]);machine->vera.audio.rate=0;machine->vera.audio.count=1024;
    wait(offset,"A:\\>");CHECK(strstr(serial+offset,"PCM FIFO timeout"));mod_clean(control,psg);
    if(getenv("JRE8BOS_MOD_CORPUS") && !strcmp(getenv("JRE8BOS_MOD_CORPUS"),"1")) {
        const char* names[]={"GAMES/MODPLAY MODS/1979AA.MOD\r","GAMES/MODPLAY MODS/STARWAR.MOD\r"};
        for(i=0;i<2;++i) {
            mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;runner.trace=mod_trace;
            offset=command(names[i],"MODPLAY: playing");started=runner.cycles;
            while(!machine->ram[mod_running_address] && !strstr(serial+offset,"A:\\>") && runner.cycles-started<100000000) cycles(1000);
            runner.trace=NULL; /* Whole-song run uses status sampling, not per-cycle profiling. */
            while(!strstr(serial+offset,"A:\\>") && runner.cycles-started<UINT64_C(2400000000)) {
                cycles(10000);
                if(machine->ram[mod_running_address] && machine->vera.audio.rate && !machine->vera.audio.count) ++mod_empty_samples;
            }
            CHECK(strstr(serial+offset,"A:\\>"));
            CHECK(!strstr(serial+offset,"failed") && mod_nonzero && !mod_empty_samples);mod_clean(control,psg);
            printf("MODPLAY %s local-corpus-%u full-song cycles=%llu no FIFO empties\n",cpu,i,(unsigned long long)(runner.cycles-started));
        }
    }
}
