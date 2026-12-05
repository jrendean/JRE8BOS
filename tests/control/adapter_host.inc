static void host_pins(unsigned char value) {
    unsigned char changed=PINB^value,saved=SREG;
    PINB=value;
    if((saved&0x80) && (GIMSK&(1<<PCIE1)) && (changed&PCMSK1)) {
        cli(); PCINT_vect(); assert(!(SREG&0x80)); SREG=saved;
    }
}
static unsigned char read_message(adapter_message_t* message) {
    unsigned char bit, idle=PINB & (unsigned char)~((1<<HOST_LATCH_BIT)|(1<<HOST_CLOCK_BIT));
    unsigned char* bytes=(unsigned char*)message;
    host_update_ready();
    if(!(PORTB&(1<<HOST_READY_BIT))) return 0;
    memset(message,0,sizeof *message);
    host_pins(idle|(1<<HOST_LATCH_BIT));
    for(bit=0;bit<32;++bit) {
        if(PORTB&(1<<HOST_DATA_BIT)) bytes[bit>>3]|=(1<<(bit&7));
        host_pins(PINB|(1<<HOST_CLOCK_BIT));
        host_pins(PINB&(unsigned char)~(1<<HOST_CLOCK_BIT));
    }
    host_pins(idle); return 1;
}
