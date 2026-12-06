/* Independent overwrite/bank source model; execute the production loader policy.
 * This fixture owns $4200-$5200, outside its small low-RAM test context. */
static unsigned int module_reads,module_loads;
static unsigned char module_fault,module_store_fault;
static unsigned char module_store(unsigned char id,unsigned int at,unsigned int n,unsigned char* fixed) {
    (void)id;(void)at;(void)n;(void)fixed;return (unsigned char)!module_store_fault;
}
static const app_overlay_cache_api module_api={module_store};
static unsigned char module_read(unsigned char id,unsigned int at,unsigned char* out,unsigned int n,unsigned int* done) {
    unsigned int i;(void)id;
    if(module_fault) {module_fault=0;*done=0;return MEMORY_BANK_BAD_RANGE;}
    module_reads+=n;
    for(i=0;i<n;++i) out[i]=(unsigned char)((at+i)^0xA5);
    *done=n;return MEMORY_BANK_OK;
}
static void* module_load(const char* path,unsigned char kind,unsigned int n,const unsigned int* exact) {
    (void)path;(void)kind;(void)n;
    ++module_loads;memset((void*)APP_OVERLAY_BASE,0xA5,exact[0]);
    return (void*)&module_api;
}
static void test_modules(void) {
    unsigned char role;unsigned int before;
    static const unsigned int expected[]={1280,2304,768,3072,3584,3840};
    static const unsigned char roles[]={0,1,3,4,5,6};
    services.input_poll=poll_input;
    services.mem_bank_object_read=read_object;
    state_store=0;interpreter.spare=1;io_store=2;
    cache_valid=engine_dirty=0;module_loads=module_reads=0;
    incoming_at=incoming_count=0;
    /* No valid cache means full loading, even with a zero dirty watermark. */
    if(!load_module(2) || module_loads!=1 || !(cache_valid&4) || engine_dirty!=1) {frontend_input_failure=__LINE__;return;}
    for(role=0;role<6;++role) {
        if(!load_module(roles[role])) {frontend_input_failure=__LINE__;return;}
        /* Preserve an untouched suffix sentinel; copy exactly the independently
         * calculated page-rounded payload+BSS extent, including BSS tails. */
        memset((void*)APP_OVERLAY_BASE,0x5A,4096);
        module_reads=0;
        if(!load_module(2) || module_reads!=expected[role] || engine_dirty!=1 ||
           *((unsigned char*)APP_OVERLAY_BASE)!=0xA5 ||
           *((unsigned char*)(APP_OVERLAY_BASE+expected[role]))!=0x5A) {frontend_input_failure=__LINE__;return;}
    }
    load_module(1);load_module(0);module_reads=0;load_module(2);
    if(module_reads!=2304) {frontend_input_failure=__LINE__;return;} /* High water, not last module. */
    module_reads=0;load_module(2);
    if(module_reads!=256) {frontend_input_failure=__LINE__;return;} /* Mutable prefix always refreshed. */
    engine_dirty=255;module_reads=0;load_module(2);
    if(module_reads!=4096) {frontend_input_failure=__LINE__;return;} /* Unpinned writes invalidate suffix. */
    load_module(0);module_fault=1;before=module_loads;load_module(2);
    if(module_loads!=before+1 || !(cache_valid&4)) {frontend_input_failure=__LINE__;return;}
    cache_valid&=(unsigned char)~4;module_store_fault=1;load_module(2);
    if(cache_valid&4) {frontend_input_failure=__LINE__;return;}
    module_store_fault=0;before=module_loads;load_module(2);
    if(module_loads!=before+1 || !(cache_valid&4)) {frontend_input_failure=__LINE__;return;}
    load_module(0);memset((void*)BASIC_CONTROL_BSS,0xFF,BASIC_CONTROL_BSS_BYTES);load_module(0);
    for(before=0;before<BASIC_CONTROL_BSS_BYTES;++before)
        if(*((unsigned char*)BASIC_CONTROL_BSS+before)) {frontend_input_failure=__LINE__;return;}
}
