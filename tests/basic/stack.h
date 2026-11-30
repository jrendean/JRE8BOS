/* Read-only instruction-boundary sampling through the existing trace hook.
 * No emulator/device changes, guest instrumentation or stack canary writes. */
static unsigned char stack_enabled,stack_armed,stack_active;
static uint16_t stack_return_pc,stack_soft_min,stack_z80_min,stack_entry_z80;
static uint8_t stack_hardware_min,stack_entry_hardware;
static void stack_report(void) {
    if(machine->board->id==EMU_6502) {
        printf("STACK cpu=6502 soft_used=%u soft_margin=%d hardware_total=%u hardware_extra=%u\n",
            0x7f00-stack_soft_min,(int)stack_soft_min-0x7d00,
            255-stack_hardware_min,stack_entry_hardware-stack_hardware_min);
        CHECK(stack_soft_min>=0x7d00);
    } else {
        printf("STACK cpu=z80 entry_sp=%04X minimum_sp=%04X extra=%u reserved_margin=%u\n",
            stack_entry_z80,stack_z80_min,stack_entry_z80-stack_z80_min,stack_z80_min-0x8000);
        CHECK(stack_z80_min>=0x8000);
    }
    fflush(stdout);
}
static void inspect_trace(void* context,const emu_cpu_cycle* cycle,emu_result result) {
    uint16_t pc,soft; uint8_t op; emu_cpu_state state;
    if(prof_enabled) prof_trace(context,cycle,result);
    if(!stack_enabled || !cycle->sync) return;
    pc=(uint16_t)cycle->bus.address;
    if(stack_armed && pc==0x2d00) {
        stack_armed=0; stack_active=1; stack_return_pc=prof_return();
        state=emu_cpu_inspect(runner.cpu);
        stack_soft_min=0x7f00; stack_hardware_min=stack_entry_hardware=state.s;
        stack_z80_min=stack_entry_z80=state.sp;
    }
    if(!stack_active) return;
    if(pc==stack_return_pc) { stack_active=0; stack_report(); return; }
    state=emu_cpu_inspect(runner.cpu);
    if(machine->board->id==EMU_6502) {
        if(state.s<stack_hardware_min) stack_hardware_min=state.s;
        op=machine->ram[pc];
        /* c_sp is ZP $00 in the shipped linker layouts. Sample at calls,
         * returns and direct stack accesses, after paired-byte adjustments;
         * sampling every instruction could mistake a torn pointer for use. */
        if(op==0x20 || op==0x60 || ((op==0x91 || op==0x92) && machine->ram[(uint16_t)(pc+1)]==0)) {
            soft=(uint16_t)(machine->ram[0]+256U*machine->ram[1]);
            if(soft<stack_soft_min) stack_soft_min=soft;
        }
    } else if(state.sp<stack_z80_min) stack_z80_min=state.sp;
}
