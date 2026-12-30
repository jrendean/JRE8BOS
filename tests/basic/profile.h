/* Host-only cycle attribution through the existing emulator trace hook.
 * Inclusive call scopes become exclusive buckets: nested bank transfers are
 * charged to banks rather than expression evaluation. No guest instrumentation. */
enum { PROF_OTHER,PROF_LOAD,PROF_BANK,PROF_EXPR,PROF_CACHE,PROF_INPUT,PROF_PREPARE,PROF_RESIDENT_BANK,PROF_CACHE_BANK,PROF_KINDS };
typedef struct { uint16_t pc; unsigned char kind; const char* name; uint64_t calls; } prof_watch;
typedef struct { unsigned char payload[15104]; unsigned int size,first,immutable_end; prof_watch watch[20]; unsigned int count; } prof_module;
enum { PROF_MODULE_ROLES=11 }; /* Fixed frontend plus ten app-local roles. */
static prof_module prof_modules[PROF_MODULE_ROLES+1]; /* Last entry is resident SYSTEM code. */
static struct { uint16_t ret,entry; unsigned char kind,transfer,from; uint64_t started,reads,writes; } prof_stack[64];
static unsigned int prof_depth,prof_role;
static uint64_t prof_cycles[PROF_KINDS],prof_calls[PROF_KINDS];
static unsigned char prof_enabled,prof_sync;
static uint64_t prof_mapped_reads,prof_mapped_writes;
static uint64_t prof_elapsed;
static uint16_t prof_load_entry,prof_restore_entry;
static const char* prof_names[]={"none","BASIC","FWRITE","BASICIO","BASICSTR","BASICMEM","BASICCTL","BASICDEV","BASICFIL","BASICEXT","BASICRTC"};
static struct { uint64_t calls,cycles,reads,writes; } prof_transfers[PROF_MODULE_ROLES][PROF_MODULE_ROLES][2];
static void prof_step_begin(void) {
    unsigned int role,i;
    memset(prof_transfers,0,sizeof prof_transfers);
    for(role=0;role<=PROF_MODULE_ROLES;++role) for(i=0;i<prof_modules[role].count;++i) prof_modules[role].watch[i].calls=0;
}
static unsigned int prof_lookup(FILE* file,const char* symbol) {
    char line[4096]; const char* p; unsigned int value;
    rewind(file);
    while(fgets(line,sizeof line,file)) {
        p=strstr(line,symbol);
        if(p && (p[strlen(symbol)]==' ' || p[strlen(symbol)]=='\t') &&
           (sscanf(p+strlen(symbol)," %x",&value)==1 || sscanf(p+strlen(symbol)," = $%x",&value)==1)) {
            return value;
        }
    }
    return 0;
}
static unsigned int prof_symbol(const char* path,const char* symbol) {
    FILE* file=fopen(path,"r");
    unsigned int value;
    CHECK(file);
    value=prof_lookup(file,symbol);
    fclose(file);
    return value;
}
static void prof_add(prof_module* m,const char* map,const char* name,unsigned char kind) {
    unsigned int pc=prof_symbol(map,name);
    if(pc) { CHECK(m->count<20); m->watch[m->count].pc=(uint16_t)pc;
        m->watch[m->count].name=name; m->watch[m->count++].kind=kind; }
}
static void prof_identify(void) {
    unsigned int role;
    prof_role=0;
    for(role=1;role<PROF_MODULE_ROLES;++role) if(!memcmp(machine->ram+0x4200+prof_modules[role].first,prof_modules[role].payload+prof_modules[role].first,prof_modules[role].size-prof_modules[role].first)) { prof_role=role; break; }
}
static uint16_t prof_return(void) {
    emu_cpu_state s=emu_cpu_inspect(runner.cpu); uint16_t at,value;
    if(machine->board->id==EMU_6502) {
        at=(uint16_t)(0x100|((s.s+1)&255)); value=machine->ram[at];
        at=(uint16_t)(0x100|((s.s+2)&255)); return (uint16_t)(value+256*machine->ram[at]+1);
    }
    at=s.sp; value=machine->ram[at]; return (uint16_t)(value+256*machine->ram[(uint16_t)(at+1)]);
}
static void prof_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    unsigned int i,role; uint16_t pc; unsigned char kind=0;
    (void)context; (void)result;
    if(cycle->sync && !prof_sync) {
        pc=(uint16_t)cycle->bus.address;
        while(prof_depth && prof_stack[prof_depth-1].ret==pc) {
            if((prof_stack[prof_depth-1].kind==PROF_LOAD || prof_stack[prof_depth-1].kind==PROF_CACHE)) prof_identify();
            if(prof_stack[prof_depth-1].transfer) {
                unsigned int at=prof_depth-1,from=prof_stack[at].from,mode=prof_stack[at].transfer-1;
                if(!prof_role) {
                    unsigned r,n;
                    fprintf(stderr,"Unknown module after transfer from=%s mode=%u at PC=%04X\n",prof_names[from],mode,pc);
                    for(r=1;r<PROF_MODULE_ROLES;++r) {
                        for(n=prof_modules[r].first;n<prof_modules[r].size;++n)
                            if(machine->ram[0x4200+n]!=prof_modules[r].payload[n]) break;
                        fprintf(stderr,"  %s first mismatch +%u actual=%02X expected=%02X\n",prof_names[r],n,
                            machine->ram[0x4200+n],prof_modules[r].payload[n]);
                    }
                }
                CHECK(prof_role>0 && prof_role<PROF_MODULE_ROLES);
                ++prof_transfers[from][prof_role][mode].calls;
                prof_transfers[from][prof_role][mode].cycles+=prof_elapsed-prof_stack[at].started;
                prof_transfers[from][prof_role][mode].reads+=prof_mapped_reads-prof_stack[at].reads;
                prof_transfers[from][prof_role][mode].writes+=prof_mapped_writes-prof_stack[at].writes;
            }
            --prof_depth;
        }
        role=pc>=0x8000?PROF_MODULE_ROLES:pc<0x4200?0:prof_role;
        if(role==0 || role==PROF_MODULE_ROLES || !prof_depth || prof_stack[prof_depth-1].kind!=PROF_LOAD) {
            for(i=0;i<prof_modules[role].count;++i) if(pc==prof_modules[role].watch[i].pc) {
                kind=prof_modules[role].watch[i].kind; ++prof_modules[role].watch[i].calls; break;
            }
            if(kind) {
                if(kind==PROF_RESIDENT_BANK) for(i=0;i<prof_depth;++i)
                    if(prof_stack[i].kind==PROF_CACHE) { kind=PROF_CACHE_BANK; break; }
                CHECK(prof_depth<64); prof_stack[prof_depth].entry=pc; prof_stack[prof_depth].ret=prof_return();
                prof_stack[prof_depth].transfer=(unsigned char)(pc==prof_load_entry?1:pc==prof_restore_entry?2:0);
                prof_stack[prof_depth].from=(unsigned char)prof_role;
                prof_stack[prof_depth].started=prof_elapsed;
                prof_stack[prof_depth].reads=prof_mapped_reads; prof_stack[prof_depth].writes=prof_mapped_writes;
                prof_stack[prof_depth++].kind=kind; ++prof_calls[kind];
            }
        }
    }
    if(prof_role==1 && prof_modules[1].immutable_end && cycle->active &&
       cycle->bus.space==EMU_MEMORY && cycle->bus.direction==EMU_WRITE &&
       !machine->mmu.bank_enabled && cycle->bus.address>=0x4200+prof_modules[1].first &&
       cycle->bus.address<0x4200+prof_modules[1].immutable_end) {
        unsigned int at;
        /* Loader writes are expected. Engine execution must never mutate its
         * retained CODE/RODATA suffix; mapped bank data is a different memory. */
        for(at=0;at<prof_depth;++at)
            if(prof_stack[at].kind==PROF_LOAD || prof_stack[at].kind==PROF_CACHE) break;
        CHECK(at<prof_depth);
    }
    prof_sync=(unsigned char)cycle->sync;
    ++prof_cycles[prof_depth?prof_stack[prof_depth-1].kind:PROF_OTHER];
    ++prof_elapsed;
    if(cycle->active && cycle->bus.space==EMU_MEMORY && machine->mmu.bank_enabled &&
       cycle->bus.address>=0x4000 && cycle->bus.address<0x8000) {
        if(cycle->bus.direction==EMU_READ) ++prof_mapped_reads;
        if(cycle->bus.direction==EMU_WRITE) ++prof_mapped_writes;
    }
}
static void basic_profile_init(const char* board) {
    const char* root=getenv("JRE8BOS_BASIC_PROFILE_ROOT");
    const char* modules[]={"stub","BASIC","FWRITE","BASICIO","BASICSTR","BASICMEM","BASICCTL","BASICDEV","BASICFIL","BASICEXT","BASICRTC"};
    const char* expr[]={"_basic_expression","_basic_numeric_assign","_basic_string_assign","_basic_string_print","_basic_string_number","_basic_string_compare","_basic_string_value","_basic_parse_target","_basic_string_target_parse"};
    unsigned int role,i; unsigned char header[20]; char path[1024]; FILE* file;
    if(!root) return;
    for(role=0;role<PROF_MODULE_ROLES;++role) {
        snprintf(path,sizeof path,"%s/%s/basic-build/%s.map",root,board,modules[role]);
        if(!role) {
            prof_load_entry=(uint16_t)prof_symbol(path,"_app_overlay_load");
            prof_restore_entry=(uint16_t)prof_symbol(path,"_basic_module_restore");
            CHECK(prof_load_entry && prof_restore_entry);
            prof_add(&prof_modules[role],path,"_app_overlay_load",PROF_LOAD);
            prof_add(&prof_modules[role],path,"_basic_engine_transfer",PROF_CACHE);
            prof_add(&prof_modules[role],path,"_basic_module_restore",PROF_CACHE);
            prof_add(&prof_modules[role],path,"_basic_input_capture",PROF_INPUT);
        } else {
            prof_add(&prof_modules[role],path,"_app_overlay_store",PROF_CACHE);
            prof_add(&prof_modules[role],path,"_basic_store_read",PROF_BANK);
            prof_add(&prof_modules[role],path,"_basic_store_write",PROF_BANK);
            prof_add(&prof_modules[role],path,"_basic_prepare",PROF_PREPARE);
            for(i=0;i<sizeof expr/sizeof expr[0];++i) prof_add(&prof_modules[role],path,expr[i],PROF_EXPR);
            snprintf(path,sizeof path,"%s/%s/%s.OVL",root,board,modules[role]);
            file=fopen(path,"rb"); CHECK(file); CHECK(fread(header,1,20,file)==20);
            prof_modules[role].size=(unsigned int)header[10]+256U*header[11];
            CHECK(prof_modules[role].size<=15104);
            if(role==1 && header[4]>=17) prof_modules[role].immutable_end=prof_modules[role].size;
            if(role==1 && header[4]>=17 && !strcmp(board,"6502")) {
                snprintf(path,sizeof path,"%s/%s/basic-build/BASIC.map",root,board);
                prof_modules[role].first=prof_symbol(path,"__DATA_SIZE__");
            }
            CHECK(fread(prof_modules[role].payload,1,prof_modules[role].size,file)==prof_modules[role].size); fclose(file);
            /* Identify an immutable code slice. Format 17 puts cc65's mutable
             * jmpvec at the engine prefix instead of its former trailing DATA. */
            if(prof_modules[role].size>1024) prof_modules[role].size=1024;
            CHECK(prof_modules[role].first<prof_modules[role].size);
            for(i=1;i<role;++i) {
                unsigned int first=prof_modules[role].first>prof_modules[i].first?prof_modules[role].first:prof_modules[i].first;
                unsigned int n=prof_modules[role].size<prof_modules[i].size?prof_modules[role].size:prof_modules[i].size;
                CHECK(first<n && memcmp(prof_modules[role].payload+first,prof_modules[i].payload+first,n-first));
            }
        }
    }
    snprintf(path,sizeof path,"%s/%s/%s.map",root,board,!strcmp(board,"6502")?"sys":"system");
    prof_add(&prof_modules[PROF_MODULE_ROLES],path,"_memory_bank_object_read",PROF_RESIDENT_BANK);
    prof_add(&prof_modules[PROF_MODULE_ROLES],path,"_memory_bank_object_write",PROF_RESIDENT_BANK);
    CHECK(prof_modules[PROF_MODULE_ROLES].count==2);
    prof_enabled=1;
}
static void prof_report(const uint64_t* before,const uint64_t* calls,uint64_t reads,uint64_t writes) {
    unsigned int k,from,to,mode; uint64_t transferred=0,step_cycles=0;
    const char* names[]={"other","load","bank","expression","cache","input","prepare","resident_bank","cache_bank"};
    if(!prof_enabled || !runner.trace) return;
    if(prof_depth) for(k=0;k<prof_depth;++k) fprintf(stderr,"unclosed scope kind=%u pc=%04X return=%04X\n",prof_stack[k].kind,prof_stack[k].entry,prof_stack[k].ret);
    CHECK(!prof_depth);
    printf("ATTRIBUTION");
    for(k=0;k<PROF_KINDS;++k) {
        step_cycles+=prof_cycles[k]-before[k];
        printf(" %s_cycles=%llu %s_calls=%llu",names[k],
            (unsigned long long)(prof_cycles[k]-before[k]),names[k],(unsigned long long)(prof_calls[k]-calls[k]));
    }
    printf(" mapped_read_bytes=%llu mapped_write_bytes=%llu\n",
        (unsigned long long)(prof_mapped_reads-reads),(unsigned long long)(prof_mapped_writes-writes)); fflush(stdout);
    for(from=0;from<PROF_MODULE_ROLES;++from) for(to=1;to<PROF_MODULE_ROLES;++to) for(mode=0;mode<2;++mode) {
        if(!prof_transfers[from][to][mode].calls) continue;
        transferred+=prof_transfers[from][to][mode].cycles;
        printf("TRANSFER from=%s to=%s mode=%s calls=%llu cycles=%llu read_bytes=%llu write_bytes=%llu\n",
            prof_names[from],prof_names[to],mode?"cache":"sd",
            (unsigned long long)prof_transfers[from][to][mode].calls,
            (unsigned long long)prof_transfers[from][to][mode].cycles,
            (unsigned long long)prof_transfers[from][to][mode].reads,
            (unsigned long long)prof_transfers[from][to][mode].writes);
    }
    CHECK(transferred<=step_cycles);
    for(to=1;to<PROF_MODULE_ROLES;++to) for(k=0;k<prof_modules[to].count;++k) {
        const prof_watch* w=&prof_modules[to].watch[k];
        if(w->calls && (w->kind==PROF_EXPR || w->kind==PROF_PREPARE))
            printf("ENTRY module=%s function=%s calls=%llu\n",prof_names[to],w->name,(unsigned long long)w->calls);
    }
    fflush(stdout);
}
