static unsigned int mod_running_address,mod_prepare_address,mod_channels_address;
static uint64_t mod_bytes,mod_empty_samples;
static uint32_t mod_hash;
static unsigned int mod_nonzero;
static unsigned char mod_output_rate;
static unsigned char mod_prepare_shift;
static unsigned char mod_channels;
static unsigned char mod_pan;
static unsigned int mod_pan_activity[2];
static unsigned int mod_fifo_min,mod_fifo_peak;
static unsigned int mod_ui_address;
static unsigned char mod_cell(unsigned int x,unsigned int y) {
    return machine->vera.vram[((unsigned int)machine->vera.regs[14]<<9)+y*256+x*2];
}
static unsigned int mod_pc[8],mod_ret[8];
static uint64_t mod_begin[8],mod_time[8],mod_calls[8];
static uint64_t mod_max[8],mod_prepare_cycles;
static unsigned char mod_profile_started;
static unsigned char mod_capture,mod_prefix[2][4096];
static unsigned int mod_captured;
static void mod_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    const emu_bus_access* bus=&cycle->bus;
    unsigned char pcm=(unsigned char)(machine->board->id==EMU_6502?
        bus->space==EMU_MEMORY && bus->address==0xFE7D:
        bus->space==EMU_IO && (bus->address&255)==0x7D);
    inspect_trace(context,cycle,result);
    if(machine->ram[mod_running_address] && !mod_profile_started) {
        mod_profile_started=1;
        memset(mod_time,0,sizeof mod_time);memset(mod_calls,0,sizeof mod_calls);
        memset(mod_ret,0,sizeof mod_ret);memset(mod_max,0,sizeof mod_max);
    }
    if(machine->vera.audio.rate) mod_output_rate=machine->vera.audio.rate;
    if(machine->vera.audio.rate) CHECK((machine->vera.audio.control&48)==(mod_channels==2?16:0));
    if(cycle->sync && cycle->active) {
        unsigned int k;
        for(k=0;k<8;++k) {
            if(bus->address==mod_pc[k]) {mod_ret[k]=prof_return();mod_begin[k]=runner.cycles;}
            else if(mod_ret[k] && bus->address==mod_ret[k]) {
                uint64_t elapsed=runner.cycles-mod_begin[k];mod_time[k]+=elapsed;
                if(k==7) mod_prepare_cycles=elapsed;
                if(elapsed>mod_max[k]) mod_max[k]=elapsed;
                ++mod_calls[k];mod_ret[k]=0;
            }
        }
    }
    if(pcm && cycle->active && bus->direction==EMU_WRITE) {
        if(mod_capture && mod_captured<sizeof mod_prefix[0]) mod_prefix[mod_capture-1][mod_captured++]=bus->data;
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
    /* The constrained fixture deliberately owns 23 raw banks until both runs
     * finish, then verifies the remaining bank and frees its own allocations. */
    if(getenv("JRE8BOS_MOD_EOF_ONLY")) return;
    offset=command("BANK POOL\r","A:\\>");CHECK(!strstr(serial+offset,"used"));
}
static unsigned int mod_start(const char* text) {
    unsigned int offset=command(text,"MODPLAY");uint64_t started=runner.cycles;
    while(!strstr(serial+offset,"MODPLAY: playing") && !strstr(serial+offset,"A:\\>") && runner.cycles-started<UINT64_C(1200000000)) cycles(10000);
    if(!strstr(serial+offset,"MODPLAY: playing")) stack_report();
    CHECK(strstr(serial+offset,"MODPLAY: playing"));
    if(mod_ui_address && !strstr(text," /Q")) CHECK(mod_cell(0,2)=='O' && mod_cell(0,3)=='C');
    mod_channels=machine->ram[mod_channels_address];
    CHECK(mod_channels==1 || mod_channels==2);return offset;
}
static void mod_key(unsigned char key) {send_byte(key);cycles(3000000);}
static void mod_controls(const char* cpu,unsigned char control,const unsigned char* psg) {
    unsigned int offset,i,count;uint64_t bytes;
    static const unsigned char burst[4]={'-','+','-','+'};
    mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;
    mod_capture=1;mod_captured=0;runner.trace=mod_trace;
    offset=mod_start("MODPLAY MODS/PROBE.MOD\r");cycles(15000000);
    CHECK(mod_captured==sizeof mod_prefix[0] && machine->vera.audio.rate);
    mod_key('R');cycles(5000000);CHECK(machine->vera.audio.rate && !mod_empty_samples);
    mod_key(' ');CHECK(!machine->vera.audio.rate && machine->vera.audio.count);
    count=machine->vera.audio.count;bytes=mod_bytes;
    cycles(20000000);CHECK(machine->vera.audio.count==count && mod_bytes==bytes);
    CHECK(mod_cell(0,8)=='P' && mod_cell(1,8)=='A');
    for(i=0;i<17;++i) mod_key('-');
    CHECK(!(machine->vera.audio.control&15) && machine->vera.audio.count==count && mod_bytes==bytes);
    for(i=0;i<17;++i) mod_key('+');
    CHECK((machine->vera.audio.control&15)==15 && machine->vera.audio.count==count);
    mod_key('R');CHECK(!machine->vera.audio.rate && !machine->vera.audio.count && mod_bytes==bytes);
    mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;
    mod_capture=2;mod_captured=0;
    mod_key('p');cycles(12000000);
    CHECK(machine->vera.audio.rate && mod_captured==sizeof mod_prefix[0]);
    CHECK(!memcmp(mod_prefix[0],mod_prefix[1],sizeof mod_prefix[0]));
    mod_key('-');mod_key('+');CHECK((machine->vera.audio.control&15)==15);
    CHECK(emu_uart_queue_input(&machine->uart,burst,sizeof burst,machine->now)==EMU_OK);
    cycles(3000000);CHECK((machine->vera.audio.control&15)==15 && !mod_empty_samples);
    /* Exercise actual adapter transfers as well as the faster serial path.
     * Raw make/break and mouse traffic must neither quit nor change volume. */
    adapter(0x10,0,'q',0);adapter(0x11,0,'q',0);
    adapter(0x31,5,1,0);adapter(0x30,5,4,0);
    for(i=0;i<sizeof burst;++i) adapter(0x12,0,burst[i],0);
    cycles(8000000);CHECK((machine->vera.audio.control&15)==15);CHECK(!mod_empty_samples);
    wait(offset,"A:\\>");runner.trace=NULL;mod_capture=0;
    CHECK(!strstr(serial+offset,"failed") && !mod_empty_samples);
    CHECK(mod_bytes==((uint64_t)mod_output_rate*180000000/65536)*mod_channels);
    CHECK(mod_hash==(machine->board->id==EMU_6502?0x843416E5u:0x9CA6C8B9u));
    /* Consecutive bare launches must reset defaults even with shell caching. */
    for(i=0;i<2;++i) {
        offset=mod_start(i?"MODPLAY MODS/PROBE.MOD\r":"MODPLAY MODS/PROBE.MOD /Q\r");
        cycles(5000000);
        CHECK((machine->vera.audio.control&15)==12 && machine->vera.audio.rate);
        mod_key('p');CHECK(!machine->vera.audio.rate);
        send_byte(i?3:'q');wait(offset,"A:\\>");CHECK(!strstr(serial+offset,"failed"));
        CHECK(!machine->vera.audio.rate && !machine->vera.audio.count && machine->vera.audio.control==control);
    }
    mod_clean(control,psg);
    printf("PASS: %s pause freeze, volume bounds, paused restart PCM identity, natural end, cached defaults and paused Q/Ctrl-C\n",cpu);
}
/* One generated four-voice run with a real volume key and normal cleanup.
 * Print diagnostics even if a higher rate starves playback. */
static void mod_stress_profile(const char* cpu,unsigned char control,const unsigned char* psg,unsigned int file) {
    unsigned int offset;
    unsigned long loaded=getenv("JRE8BOS_MOD_REFILL")?262140UL:2364UL,prepared;
    int quiet=getenv("JRE8BOS_MOD_QUIET")!=NULL;
    uint64_t start,sent=0,response=0;
    mod_hash=2166136261u;mod_fifo_min=4095;
    stack_enabled=stack_armed=1;runner.trace=mod_trace;
    offset=mod_start(quiet?"MODPLAY MODS/STRESS.MOD /Q\r":"MODPLAY MODS/STRESS.MOD\r");start=runner.cycles;
    mod_prepare_shift=machine->ram[mod_prepare_address];
    /* app_resource_file starts with a little-endian 32-bit size. */
    CHECK(file && file+3<0x10000);
    prepared=machine->ram[file]|((unsigned long)machine->ram[file+1]<<8)|
        ((unsigned long)machine->ram[file+2]<<16)|((unsigned long)machine->ram[file+3]<<24);
    CHECK(prepared==2108+((loaded-2108)>>mod_prepare_shift));
    printf("MODRESOURCE cpu=%s loaded=%lu prepared=%lu banks=%lu retained=%lu\n",cpu,loaded,prepared,
        (loaded+16383)/16384,(prepared+16383)/16384);
    while(!strstr(serial+offset,"A:\\>") && runner.cycles-start<UINT64_C(600000000)) {
        if(!sent && mod_bytes>(mod_output_rate<4 ? 10000UL : 80000UL)) {
            sent=runner.cycles;send_byte('-');
        }
        cycles(5000);
        if(sent && !response && (machine->vera.audio.control&15)==11) response=runner.cycles-sent;
    }
    runner.trace=NULL;
    printf("MODPROFILE cpu=%s rate=%u shift=%u bytes=%llu hash=%08X fifo=%u peak=%u empty_syncs=%llu key_cycles=%llu "
           "mix_max=%llu read_max=%llu tick_max=%llu ui_max=%llu mix=%llu span=%llu file_read=%llu ui=%llu prepare=%llu\n",
        cpu,mod_output_rate,mod_prepare_shift,(unsigned long long)mod_bytes,(unsigned int)mod_hash,
        mod_fifo_min,mod_fifo_peak,(unsigned long long)mod_empty_samples,(unsigned long long)response,
        (unsigned long long)mod_max[0],(unsigned long long)mod_max[1],(unsigned long long)mod_max[2],
        (unsigned long long)mod_max[3],(unsigned long long)mod_time[0],(unsigned long long)mod_time[5],
        (unsigned long long)mod_time[6],(unsigned long long)mod_time[3],(unsigned long long)mod_prepare_cycles);
    CHECK(strstr(serial+offset,"A:\\>") && !strstr(serial+offset,"failed") && mod_nonzero);
    CHECK(mod_channels==2 && mod_bytes==((uint64_t)mod_output_rate*768000000/65536)*2);
    CHECK(response && mod_calls[0] && mod_calls[1]);
    CHECK(quiet ? !mod_calls[3] : mod_calls[3]>0);
    mod_clean(control,psg);
}
static void test_modplay(const char* cpu) {
    FILE* map=fopen("MODPLAY.map","r");
    unsigned int offset,i,j,file_address;
    unsigned char psg[64],control=machine->vera.audio.control;uint64_t started;
    CHECK(map);
    mod_running_address=prof_lookup(map,"_modplay_running");CHECK(mod_running_address);
    mod_prepare_address=prof_lookup(map,"_modplay_preparation_shift");CHECK(mod_prepare_address);
    mod_channels_address=prof_lookup(map,"_modplay_channels");CHECK(mod_channels_address);
    mod_ui_address=prof_lookup(map,"_app_mod_ui_begin");
    mod_pc[0]=prof_lookup(map,"_app_pcm_mix");mod_pc[1]=prof_lookup(map,"_app_resource_read");mod_pc[2]=prof_lookup(map,"_app_mod_tick");
    mod_pc[3]=prof_lookup(map,"_app_mod_ui_step");mod_pc[4]=prof_lookup(map,"_app_control_poll_abort");
    mod_pc[5]=prof_lookup(map,"_app_pcm_mix_span");mod_pc[6]=prof_lookup(map,"_app_resource_file_read");
    mod_pc[7]=prof_lookup(map,"_app_mod_prepare");
    file_address=prof_lookup(map,"_modplay_file");
    fclose(map);
    memcpy(psg,machine->vera.vram+0x1F9C0,64);
    if(getenv("JRE8BOS_MOD_PROFILE")) {mod_stress_profile(cpu,control,psg,file_address);return;}
    if(getenv("JRE8BOS_MOD_CONTROLS_ONLY")) {mod_controls(cpu,control,psg);return;}
    if(getenv("JRE8BOS_MOD_WARM_ONLY")) goto warm;
    if(getenv("JRE8BOS_MOD_LARGE_ONLY") || getenv("JRE8BOS_MOD_CORPUS_ONLY")) goto corpus;
    if(getenv("JRE8BOS_MOD_EOF_ONLY")) {
        for(i=0;i<23;++i) {
            offset=command("BANK ALLOC\r","A:\\>"); CHECK(strstr(serial+offset,"Allocated bank $"));
        }
    }
    for(i=0;i<2;++i) {
        mod_bytes=mod_empty_samples=mod_nonzero=0;mod_output_rate=0;mod_hash=2166136261u;
        memset(mod_time,0,sizeof mod_time);memset(mod_calls,0,sizeof mod_calls);memset(mod_ret,0,sizeof mod_ret);
        stack_enabled=stack_armed=1;runner.trace=mod_trace;
        offset=mod_start(getenv("JRE8BOS_MOD_EOF_ONLY")?
            "MODPLAY MODS/BANKFIT.MOD\r":"MODPLAY MODS/PROBE.MOD\r");
        started=runner.cycles;
        if(i) {
            char image_path[100];cycles(15000000);
            if(mod_ui_address) {
                CHECK(mod_cell(7,4)=='0' && mod_cell(8,4)=='1' && mod_cell(12,4)=='6' && mod_cell(13,4)=='4');
                snprintf(image_path,sizeof image_path,"modplay-%s.bmp",cpu);frame(image_path);
            }
            send_byte(3);
        }
        wait(offset,"A:\\>");runner.trace=NULL;
        printf("MODPROFILE cpu=%s bytes=%llu mix=%llu/%llu read=%llu/%llu tick=%llu/%llu\n",cpu,(unsigned long long)mod_bytes,
            (unsigned long long)mod_time[0],(unsigned long long)mod_calls[0],(unsigned long long)mod_time[1],(unsigned long long)mod_calls[1],
            (unsigned long long)mod_time[2],(unsigned long long)mod_calls[2]);
        CHECK(!strstr(serial+offset,"underrun") && !strstr(serial+offset,"failed"));
        CHECK(mod_bytes>1024 && mod_nonzero && !mod_empty_samples);
        mod_prepare_shift=machine->ram[mod_prepare_address];
        if(!i) {
            CHECK(mod_output_rate && mod_bytes==((uint64_t)mod_output_rate*180000000/65536)*mod_channels);
            if(mod_channels==1 && mod_prepare_shift==1 && mod_output_rate==24) CHECK(mod_hash==0xC958C5C9u);
            if(mod_channels==1 && mod_prepare_shift==1 && mod_output_rate==12) CHECK(mod_hash==0xA9847260u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==32) CHECK(mod_hash==0xD4169492u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==16) CHECK(mod_hash==0x83CF5B26u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==20) CHECK(mod_hash==0x462FE8E9u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==24) CHECK(mod_hash==0x9CA6C8B9u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==22) CHECK(mod_hash==0xB151B422u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==36) CHECK(mod_hash==0xAC7A1E4Eu);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==40) CHECK(mod_hash==0xD4E264F8u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==48) CHECK(mod_hash==0x14653607u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==23) CHECK(mod_hash==0x35C50635u);
            if(mod_channels==2 && mod_prepare_shift==1 && mod_output_rate==52) CHECK(mod_hash==0x843416E5u);
        }
        printf("MODPLAY %s %s bytes=%llu hash=%08X empty_observations=%llu cycles=%llu\n",cpu,i?"cancel":"natural",
            (unsigned long long)mod_bytes,(unsigned int)mod_hash,(unsigned long long)mod_empty_samples,(unsigned long long)(runner.cycles-started));
        mod_clean(control,psg);
    }
    if(getenv("JRE8BOS_MOD_EOF_ONLY")) {
        char release[32];
        offset=command("BANK ALLOC\r","A:\\>"); CHECK(strstr(serial+offset,"Allocated bank $1F"));
        for(i=8;i<32;++i) {
            snprintf(release,sizeof release,"BANK FREE $%02X\r",i);
            offset=command(release,"A:\\>"); CHECK(!strstr(serial+offset,"ERR:"));
        }
        offset=command("BANK POOL\r","A:\\>"); CHECK(!strstr(serial+offset,"used"));
        printf("PASS: %s bank-aligned MOD with one free bank, PCM hash, cancel and cleanup\n",cpu);
        return;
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
        offset=mod_start("MODPLAY MODS/PAN.MOD\r");wait(offset,"A:\\>");
        runner.trace=NULL;mod_pan=0;
        CHECK(!strstr(serial+offset,"failed") && !mod_empty_samples && mod_pan_activity[0] && mod_pan_activity[1]);
        mod_clean(control,psg);printf("MODPLAY %s stereo L,R,R,L isolation PASS\n",cpu);
    }
    mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;runner.trace=mod_trace;
    offset=mod_start("MODPLAY MODS/STRESS.MOD\r");started=runner.cycles;
    wait(offset,"A:\\>");runner.trace=NULL;
    CHECK(!strstr(serial+offset,"failed") && !mod_empty_samples && mod_nonzero);
    CHECK(mod_bytes==((uint64_t)mod_output_rate*46875/4)*mod_channels);
    printf("MODPLAY %s four-voice-30.72s bytes=%llu hash=%08X no FIFO empties\n",cpu,(unsigned long long)mod_bytes,(unsigned int)mod_hash);
    mod_clean(control,psg);
    offset=command("MODPLAY MODS/PROBE.MOD\r","MODPLAY: loading");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("MODPLAY MODS/PROBE.MOD\r","MODPLAY: preparing");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("MODPLAY MODS/BADFX.MOD\r","A:\\>");CHECK(strstr(serial+offset,"unsupported"));mod_clean(control,psg);
    offset=command("MODPLAY MODS/SHORT.MOD\r","A:\\>");CHECK(strstr(serial+offset,"truncated"));mod_clean(control,psg);
    offset=command("MODPLAY MODS/ABSENT.MOD\r","A:\\>");CHECK(strstr(serial+offset,"failed"));mod_clean(control,psg);
    offset=command("MODPLAY MODS/BIG.MOD\r","A:\\>");CHECK(strstr(serial+offset,"failed") && !strstr(serial+offset,"playing"));mod_clean(control,psg);
    offset=command("MODPLAY MODS/TOOBIG.MOD\r","A:\\>");CHECK(strstr(serial+offset,"file too large") && !strstr(serial+offset,"playing"));mod_clean(control,psg);
    /* A full-size part must not reserve an empty EOF object. All other catalog
     * slots stay owned, and cancellation must preserve those unrelated owners. */
    for(i=0;i<3;++i) {offset=command("BANK LOAD MODS/PROBE.MOD\r","A:\\>");CHECK(strstr(serial+offset,"Loaded"));}
    offset=mod_start("MODPLAY MODS/EXACT.MOD\r");started=runner.cycles;
    CHECK(file_address && machine->ram[file_address+4]==1);
    while(!machine->ram[mod_running_address] && runner.cycles-started<100000000) cycles(1000);
    CHECK(machine->ram[mod_running_address]);send_byte(3);wait(offset,"A:\\>");CHECK(!strstr(serial+offset,"failed"));
    offset=command("BANK LIST\r","A:\\>");
    {
        const char* owner=serial+offset;
        for(j=0;j<3;++j) {owner=strstr(owner,"PROBE");CHECK(owner);owner+=5;}
        CHECK(!strstr(owner,"PROBE"));
    }
    command("BANK RELEASE 0\r","A:\\>");command("BANK RELEASE 1\r","A:\\>");command("BANK RELEASE 2\r","A:\\>");mod_clean(control,psg);
    offset=mod_start("MODPLAY MODS/PROBE.MOD\r");send_byte(3);wait(offset,"A:\\>");
    CHECK(!strstr(serial+offset,"failed"));mod_clean(control,psg);
    /* Inject a stopped PCM clock/never-low FIFO through existing device state;
     * this is a failure probe, not an emulator behavior change. */
    offset=command("MODPLAY MODS/PROBE.MOD\r","MODPLAY: playing");started=runner.cycles;
    while(!machine->ram[mod_running_address] && runner.cycles-started<100000000) cycles(1000);
    CHECK(machine->ram[mod_running_address]);machine->vera.audio.rate=0;machine->vera.audio.count=1024;
    wait(offset,"A:\\>");CHECK(strstr(serial+offset,"PCM FIFO timeout"));mod_clean(control,psg);
corpus:
    if(getenv("JRE8BOS_MOD_LARGE_ONLY")) CHECK(getenv("JRE8BOS_MOD_LARGE") && !strcmp(getenv("JRE8BOS_MOD_LARGE"),"1"));
    if(getenv("JRE8BOS_MOD_CORPUS") && !strcmp(getenv("JRE8BOS_MOD_CORPUS"),"1")) {
        const char* names[]={"MODPLAY MODS/1979AA.MOD\r","MODPLAY MODS/STARWAR.MOD\r"};
        for(i=0;i<((getenv("JRE8BOS_MOD_LARGE_ONLY") || getenv("JRE8BOS_MOD_CORPUS_ONLY"))?0u:2u);++i) {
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
            const char* large[]={"AIRWOLF.MOD","TAKME.MOD","TAKHOT.MOD","KRULL.MOD","MACGYVER.MOD","RED.MOD","RIGITAL.MOD","ROCKYTOP.MOD","T2.MOD","BLADERAV.MOD"};char cmd[80];
            if(getenv("JRE8BOS_MOD_CORPUS_ONLY")) CHECK(getenv("JRE8BOS_MOD_EXTRA_CORPUS"));
            for(i=0;i<10;++i) {
                const char* selected=getenv("JRE8BOS_MOD_LARGE_SONG");
                const char* seconds=getenv("JRE8BOS_MOD_LARGE_SECONDS");
                unsigned long duration=seconds?strtoul(seconds,NULL,10):30;
                CHECK(duration>=30 && duration<=1800);
                if(getenv("JRE8BOS_MOD_CORPUS_ONLY") && i<3) continue;
                if(!getenv("JRE8BOS_MOD_CORPUS_ONLY") && i>=3 && (!selected || !*selected)) continue;
                if(selected && *selected && strcmp(selected,large[i])) continue;
                if(i==2 && (!selected || !*selected)) continue;
                /* The staging driver enables these only when local files exist. */
                if(!getenv("JRE8BOS_MOD_LARGE") || strcmp(getenv("JRE8BOS_MOD_LARGE"),"1")) break;
                snprintf(cmd,sizeof cmd,"MODPLAY MODS/%s\r",large[i]);
                mod_bytes=mod_empty_samples=mod_nonzero=0;mod_hash=2166136261u;runner.trace=mod_trace;
                mod_fifo_min=4095;mod_fifo_peak=0;
                memset(mod_time,0,sizeof mod_time);memset(mod_calls,0,sizeof mod_calls);memset(mod_ret,0,sizeof mod_ret);
                memset(mod_max,0,sizeof mod_max);
                mod_profile_started=0;
                stack_enabled=stack_armed=1;
                offset=mod_start(cmd);started=runner.cycles;
                mod_prepare_shift=machine->ram[mod_prepare_address];
                CHECK(file_address);
                {
                    unsigned int at=file_address;
                    uint32_t size=(uint32_t)machine->ram[at]|((uint32_t)machine->ram[at+1]<<8)|((uint32_t)machine->ram[at+2]<<16)|((uint32_t)machine->ram[at+3]<<24);
                    CHECK(size && (uint32_t)machine->ram[at+4]==(size+65534u)/65535u);
                }
                while(!strstr(serial+offset,"A:\\>") && runner.cycles-started<(uint64_t)duration*10000000) cycles(10000);
                if(!strstr(serial+offset,"A:\\>")) {send_byte(3);wait(offset,"A:\\>");}
                runner.trace=NULL;
                printf("MODMAX mix=%llu read=%llu tick=%llu ui=%llu poll=%llu\n",(unsigned long long)mod_max[0],(unsigned long long)mod_max[1],(unsigned long long)mod_max[2],(unsigned long long)mod_max[3],(unsigned long long)mod_max[4]);
                printf("MODCOST span=%llu view=%llu ui=%llu poll=%llu\n",(unsigned long long)mod_time[5],(unsigned long long)mod_time[6],(unsigned long long)mod_time[3],(unsigned long long)mod_time[4]);
                printf("MODPREP cpu=%s file=%s cycles=%llu\n",cpu,large[i],(unsigned long long)mod_prepare_cycles);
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
