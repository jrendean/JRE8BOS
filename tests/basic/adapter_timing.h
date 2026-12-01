/* Observe actual host clock writes; the GPIO model itself does not model the
 * ATtiny ISR's minimum service time. No guest or emulator instrumentation. */
static uint8_t adapter_previous;
static uint64_t adapter_edge,adapter_phase_min;
static unsigned int adapter_phases;
static unsigned char adapter_observe,adapter_time_head,adapter_time_tail,adapter_time_count;
static uint64_t adapter_queued[16],adapter_wait_max;
static unsigned int adapter_messages;
static void adapter_timing_begin(void) {
    adapter_previous=machine->gpio.ppi[0].latch[1];
    adapter_edge=adapter_phases=adapter_messages=0; adapter_phase_min=UINT64_MAX;
    adapter_time_head=adapter_time_tail=adapter_time_count=0;
    adapter_wait_max=0; adapter_observe=1;
}
static void adapter_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    const emu_bus_access* bus=&cycle->bus;
    unsigned char port=(unsigned char)(machine->board->id==EMU_6502?
        bus->space==EMU_MEMORY && bus->address==0xfe41:
        bus->space==EMU_IO && (bus->address&255)==0x41);
    if(cycle->active && bus->direction==EMU_WRITE && port) {
        if(adapter_observe && (bus->data&0x10) && !(adapter_previous&0x10)) {
            uint64_t delay;
            CHECK(adapter_time_count);
            delay=runner.cycles-adapter_queued[adapter_time_tail];
            if(delay>adapter_wait_max) adapter_wait_max=delay;
            adapter_time_tail=(unsigned char)((adapter_time_tail+1)&15);
            --adapter_time_count; ++adapter_messages;
        }
        CHECK(!((bus->data^adapter_previous)&0xcf)); /* preserve shared pins */
        if((bus->data&0x10) && (adapter_previous&0x10) &&
           ((bus->data^adapter_previous)&0x20)) {
            if(adapter_edge) {
                uint64_t duration=runner.cycles-adapter_edge;
                if(duration<adapter_phase_min) adapter_phase_min=duration;
                ++adapter_phases;
            }
            adapter_edge=runner.cycles;
        } else if(!(bus->data&0x10)) adapter_edge=0;
        adapter_previous=bus->data;
    }
    inspect_trace(context,cycle,result);
}
