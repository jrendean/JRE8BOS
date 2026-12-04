static unsigned int mod_running_address;
static uint64_t mod_bytes,mod_empty_samples;
static uint32_t mod_hash;
static unsigned int mod_nonzero;
static unsigned char mod_output_rate;
static unsigned char mod_prepare_shift;
static unsigned char mod_channels;
static unsigned char mod_pan;
static unsigned int mod_pan_activity[2];
static unsigned int mod_fifo_min,mod_fifo_peak;
static unsigned int mod_pc[3],mod_ret[3];
static uint64_t mod_begin[3],mod_time[3],mod_calls[3];
static uint64_t mod_max[3];
static void mod_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    const emu_bus_access* bus=&cycle->bus;
    unsigned char pcm=(unsigned char)(machine->board->id==EMU_6502?
        bus->space==EMU_MEMORY && bus->address==0xFE7D:
        bus->space==EMU_IO && (bus->address&255)==0x7D);
    inspect_trace(context,cycle,result);
    if(machine->vera.audio.rate) mod_output_rate=machine->vera.audio.rate;
    if(machine->vera.audio.rate) CHECK((machine->vera.audio.control&48)==(mod_channels==2?16:0));
    if(cycle->sync && cycle->active) {
        unsigned int k;
        for(k=0;k<3;++k) {
            if(bus->address==mod_pc[k]) {mod_ret[k]=prof_return();mod_begin[k]=runner.cycles;}
            else if(mod_ret[k] && bus->address==mod_ret[k]) {
                uint64_t elapsed=runner.cycles-mod_begin[k];mod_time[k]+=elapsed;
                if(elapsed>mod_max[k]) mod_max[k]=elapsed;
                ++mod_calls[k];mod_ret[k]=0;
            }
        }
    }
    if(pcm && cycle->active && bus->direction==EMU_WRITE) {
        if(mod_pan) {
            uint64_t frame=mod_bytes/2,slot=frame*65536/((uint64_t)mod_output_rate*24000000);
            uint64_t edge=slot*mod_output_rate*24000000/65536;
            uint64_t next_edge=(slot+1)*mod_output_rate*24000000/65536;
            unsigned int side=(unsigned int)(mod_bytes&1);
            if(bus->data) ++mod_pan_activity[side];
            /* Independent rational-time oracle: allow two rounding samples
             * on either side of the tracker tick boundary. */
            if(slot<4 && frame>edge+1 && frame+2<next_edge && bus->data && side!=(unsigned int)(slot==1 || slot==2)) {
                fprintf(stderr,"PAN mismatch frame=%llu slot=%llu edge=%llu rate=%u side=%u value=%u\n",
                    (unsigned long long)frame,(unsigned long long)slot,(unsigned long long)edge,mod_output_rate,side,bus->data);
                CHECK(0);
            }
        }
        /* The candidate stays below full, so no PCM write can be discarded. */
        CHECK(machine->vera.audio.count<4095);
        if(machine->vera.audio.count>mod_fifo_peak) mod_fifo_peak=machine->vera.audio.count;
        ++mod_bytes;mod_hash=(mod_hash^bus->data)*16777619u;
        if(bus->data) ++mod_nonzero;
    }
    if(cycle->sync && machine->ram[mod_running_address] && machine->vera.audio.rate) {
        if(machine->vera.audio.count<mod_fifo_min) mod_fifo_min=machine->vera.audio.count;
        if(!machine->vera.audio.count) ++mod_empty_samples;
    }
}
static void mod_clean(unsigned char control,const unsigned char* psg) {
    unsigned int offset;
    CHECK(!machine->vera.audio.rate && !machine->vera.audio.count && machine->vera.audio.control==control);
    CHECK(!memcmp(psg,machine->vera.vram+0x1F9C0,64) && !machine->mmu.bank_enabled);
    offset=command("BANK POOL\r","A:\\>");CHECK(!strstr(serial+offset,"used"));
}
static unsigned int mod_start(const char* text) {
    unsigned int offset=command(text,"MODPLAY");uint64_t started=runner.cycles;
    while(!strstr(serial+offset,"MODPLAY: playing") && !strstr(serial+offset,"A:\\>") && runner.cycles-started<UINT64_C(1200000000)) cycles(10000);
    if(!strstr(serial+offset,"MODPLAY: playing")) stack_report();
    CHECK(strstr(serial+offset,"MODPLAY: playing"));
    mod_channels=machine->ram[prof_symbol(getenv("JRE8BOS_MODPLAY_MAP"),"_modplay_channels")];
    CHECK(mod_channels==1 || mod_channels==2);return offset;
}
static void test_modplay(const char* cpu) {
    const char* map=getenv("JRE8BOS_MODPLAY_MAP");unsigned int offset,i,j;
    unsigned char psg[64],control=machine->vera.audio.control;uint64_t started;
    CHECK(map);mod_running_address=prof_symbol(map,"_modplay_running");CHECK(mod_running_address);
    CHECK(prof_symbol(map,"_modplay_preparation_shift"));
    CHECK(prof_symbol(map,"_modplay_channels"));
    mod_pc[0]=prof_symbol(map,"_app_pcm_mix");mod_pc[1]=prof_symbol(map,"_app_resource_read");mod_pc[2]=prof_symbol(map,"_app_mod_tick");
    memcpy(psg,machine->vera.vram+0x1F9C0,64);
    if(getenv("JRE8BOS_MOD_WARM_ONLY")) goto warm;
    if(getenv("JRE8BOS_MOD_LARGE_ONLY")) goto corpus;
    for(i=0;i<2;++i) {
        mod_bytes=mod_empty_samples=mod_nonzero=0;mod_output_rate=0;mod_hash=2166136261u;
        memset(mod_time,0,sizeof mod_time);memset(mod_calls,0,sizeof mod_calls);memset(mod_ret,0,sizeof mod_ret);
        stack_enabled=stack_armed=1;runner.trace=mod_trace;
        offset=mod_start("GAMES/MODPLAY MODS/PROBE.MOD\r");
        started=runner.cycles;
        if(i) {cycles(15000000);send_byte(3);}
        wait(offset,"A:\\>");runner.trace=NULL;
        printf("MODPROFILE cpu=%s bytes=%llu mix=%llu/%llu read=%llu/%llu tick=%llu/%llu\n",cpu,(unsigned long long)mod_bytes,
            (unsigned long long)mod_time[0],(unsigned long long)mod_calls[0],(unsigned long long)mod_time[1],(unsigned long long)mod_calls[1],
            (unsigned long long)mod_time[2],(unsigned long long)mod_calls[2]);
        CHECK(!strstr(serial+offset,"underrun") && !strstr(serial+offset,"failed"));
        CHECK(mod_bytes>1024 && mod_nonzero && !mod_empty_samples);
        mod_prepare_shift=machine->ram[prof_symbol(map,"_modplay_preparation_shift")];
        if(!i) {
            CHECK(mod_output_rate && mod_bytes==((uint64_t)mod_output_rate*180000000/65536)*mod_channels);
            if(mod_channels==1 && mod_prepare_shift==1 && mod_output_rate==24) CHECK(mod_hash==0xC958C5C9u);
            if(mod_channels==1 && mod_prepare_shift==1 && mod_output_rate==12) CHECK(mod_hash==0xA9847260u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==32) CHECK(mod_hash==0xD4169492u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==16) CHECK(mod_hash==0x83CF5B26u);
        }
        printf("MODPLAY %s %s bytes=%llu hash=%08X empty_observations=%llu cycles=%llu\n",cpu,i?"cancel":"natural",
            (unsigned long long)mod_bytes,(unsigned int)mod_hash,(unsigned long long)mod_empty_samples,(unsigned long long)(runner.cycles-started));
        mod_clean(control,psg);
    }
    if(getenv("JRE8BOS_MOD_PROBE_ONLY")) return;
warm:
    if(mod_channels==2 || getenv("JRE8BOS_MOD_WARM_ONLY")) {
        /* Real shell spelling: consecutive bare names reuse initialized DATA.
         * No BANK/other transient between runs: that would hide the bug. */
        for(i=0;i<3;++i) {
            unsigned int cache=machine->board->id==EMU_6502?0x80E0:0xFE80;
            if(i) CHECK(machine->ram[cache+15] && !memcmp(machine->ram+cache,"MODPLAY.COM",11));
            mod_bytes=mod_empty_samples=mod_nonzero=0;mod_pan=0;mod_hash=2166136261u;runner.trace=mod_trace;
            offset=mod_start(i==1?"MODPLAY MODS/TAKME.MOD\r":"MODPLAY MODS/PAN.MOD\r");
            if(i==1) {cycles(100000000);send_byte(3);}
            wait(offset,"A:\\>");runner.trace=NULL;
            CHECK(!strstr(serial+offset,"failed") && mod_nonzero && !mod_empty_samples);
        }
        mod_clean(control,psg);printf("MODPLAY %s bare cached PAN/TAKME/PAN relaunch PASS\n",cpu);
        if(getenv("JRE8BOS_MOD_WARM_ONLY")) return;
    }
    if(mod_channels==2) {
        mod_bytes=mod_empty_samples=mod_nonzero=0;mod_pan_activity[0]=mod_pan_activity[1]=0;
        mod_pan=1;runner.trace=mod_trace;
        offset=mod_start("GAMES/MODPLAY MODS/PAN.MOD\r");wait(offset,"A:\\>");
        runner.trace=NULL;mod_pan=0;
        CHECK(!strstr(serial+offset,"failed") && !mod_empty_samples && mod_pan_activity[0] && mod_pan_activity[1]);
        mod_clean(control,psg);printf("MODPLAY %s stereo L,R,R,L isolation PASS\n",cpu);
    }
    mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;runner.trace=mod_trace;
    offset=mod_start("GAMES/MODPLAY MODS/STRESS.MOD\r");started=runner.cycles;
    wait(offset,"A:\\>");runner.trace=NULL;
    CHECK(!strstr(serial+offset,"failed") && !mod_empty_samples && mod_nonzero);
    CHECK(mod_bytes==((uint64_t)mod_output_rate*46875/4)*mod_channels);
    printf("MODPLAY %s four-voice-30.72s bytes=%llu hash=%08X no FIFO empties\n",cpu,(unsigned long long)mod_bytes,(unsigned int)mod_hash);
    mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: loading");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: preparing");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/BADFX.MOD\r","A:\\>");CHECK(strstr(serial+offset,"unsupported"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/SHORT.MOD\r","A:\\>");CHECK(strstr(serial+offset,"truncated"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/ABSENT.MOD\r","A:\\>");CHECK(strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/BIG.MOD\r","A:\\>");CHECK(strstr(serial+offset,"failed") && !strstr(serial+offset,"playing"));mod_clean(control,psg);
    offset=command("GAMES/MODPLAY MODS/TOOBIG.MOD\r","A:\\>");CHECK(strstr(serial+offset,"segmented capacity") && !strstr(serial+offset,"playing"));mod_clean(control,psg);
    /* A full-size part must not reserve an empty EOF object. All other catalog
     * slots stay owned, and cancellation must preserve those unrelated owners. */
    for(i=0;i<3;++i) {offset=command("BANK LOAD MODS/PROBE.MOD\r","A:\\>");CHECK(strstr(serial+offset,"Loaded"));}
    offset=mod_start("GAMES/MODPLAY MODS/EXACT.MOD\r");started=runner.cycles;
    CHECK(machine->ram[prof_symbol(map,"_modplay_file")+4]==1);
    while(!machine->ram[mod_running_address] && runner.cycles-started<100000000) cycles(1000);
    CHECK(machine->ram[mod_running_address]);send_byte(3);wait(offset,"A:\\>");CHECK(!strstr(serial+offset,"failed"));
    offset=command("BANK LIST\r","A:\\>");
    {
        const char* owner=serial+offset;
        for(j=0;j<3;++j) {owner=strstr(owner,"PROBE");CHECK(owner);owner+=5;}
        CHECK(!strstr(owner,"PROBE"));
    }
    command("BANK RELEASE 0\r","A:\\>");command("BANK RELEASE 1\r","A:\\>");command("BANK RELEASE 2\r","A:\\>");mod_clean(control,psg);
    offset=mod_start("GAMES/MODPLAY MODS/PROBE.MOD\r");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    /* Inject a stopped PCM clock/never-low FIFO through existing device state;
     * this is a failure probe, not an emulator behavior change. */
    offset=command("GAMES/MODPLAY MODS/PROBE.MOD\r","MODPLAY: playing");started=runner.cycles;
    while(!machine->ram[mod_running_address] && runner.cycles-started<100000000) cycles(1000);
    CHECK(machine->ram[mod_running_address]);machine->vera.audio.rate=0;machine->vera.audio.count=1024;
    wait(offset,"A:\\>");CHECK(strstr(serial+offset,"PCM FIFO timeout"));mod_clean(control,psg);
corpus:
    if(getenv("JRE8BOS_MOD_LARGE_ONLY")) CHECK(getenv("JRE8BOS_MOD_LARGE") && !strcmp(getenv("JRE8BOS_MOD_LARGE"),"1"));
    if(getenv("JRE8BOS_MOD_CORPUS") && !strcmp(getenv("JRE8BOS_MOD_CORPUS"),"1")) {
        const char* names[]={"GAMES/MODPLAY MODS/1979AA.MOD\r","GAMES/MODPLAY MODS/STARWAR.MOD\r"};
        for(i=0;i<(getenv("JRE8BOS_MOD_LARGE_ONLY")?0u:2u);++i) {
            mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;runner.trace=mod_trace;
            offset=mod_start(names[i]);started=runner.cycles;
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
        {
            const char* large[]={"AIRWOLF.MOD","TAKME.MOD","TAKHOT.MOD"};char cmd[80];
            for(i=0;i<3;++i) {
                const char* selected=getenv("JRE8BOS_MOD_LARGE_SONG");
                const char* seconds=getenv("JRE8BOS_MOD_LARGE_SECONDS");
                unsigned long duration=seconds?strtoul(seconds,NULL,10):30;
                CHECK(duration>=30 && duration<=1800);
                if(selected && *selected && strcmp(selected,large[i])) continue;
                if(i==2 && (!selected || !*selected)) continue;
                /* The staging driver enables these only when local files exist. */
                if(!getenv("JRE8BOS_MOD_LARGE") || strcmp(getenv("JRE8BOS_MOD_LARGE"),"1")) break;
                snprintf(cmd,sizeof cmd,"GAMES/MODPLAY MODS/%s\r",large[i]);
                mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;runner.trace=mod_trace;
                mod_fifo_min=4095;mod_fifo_peak=0;
                memset(mod_time,0,sizeof mod_time);memset(mod_calls,0,sizeof mod_calls);memset(mod_ret,0,sizeof mod_ret);
                memset(mod_max,0,sizeof mod_max);
                stack_enabled=stack_armed=1;
                offset=mod_start(cmd);started=runner.cycles;
                mod_prepare_shift=machine->ram[prof_symbol(map,"_modplay_preparation_shift")];
                CHECK(prof_symbol(map,"_modplay_file"));
                CHECK(machine->ram[prof_symbol(map,"_modplay_file")+4]==(i || mod_prepare_shift==1?2:1));
                while(!strstr(serial+offset,"A:\\>") && runner.cycles-started<(uint64_t)duration*10000000) cycles(10000);
                if(!strstr(serial+offset,"A:\\>")) {send_byte(3);wait(offset,"A:\\>");}
                runner.trace=NULL;
                printf("MODMAX mix=%llu read=%llu tick=%llu\n",(unsigned long long)mod_max[0],(unsigned long long)mod_max[1],(unsigned long long)mod_max[2]);
                printf("MODLONG cpu=%s file=%s seconds=%.3f fifo_min=%u peak=%u mix=%llu/%llu read=%llu/%llu tick=%llu/%llu\n",cpu,large[i],
                    (double)(runner.cycles-started)/10000000,mod_fifo_min,mod_fifo_peak,
                    (unsigned long long)mod_time[0],(unsigned long long)mod_calls[0],
                    (unsigned long long)mod_time[1],(unsigned long long)mod_calls[1],
                    (unsigned long long)mod_time[2],(unsigned long long)mod_calls[2]);
                CHECK(!strstr(serial+offset,"failed") && mod_nonzero && !mod_empty_samples);
                mod_clean(control,psg);
                printf("MODPLAY %s %s sustained cycles=%llu bytes=%llu no FIFO empties\n",cpu,large[i],
                    (unsigned long long)(runner.cycles-started),(unsigned long long)mod_bytes);
            }
        }
    }
}
