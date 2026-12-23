/* The exact same pin sequences run against simavr and the production core. */
#include "jre8emu/avr.h"
#include "adapter_protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef emu_avr avr_t;
typedef uint64_t avr_cycle_count_t;
typedef struct { emu_avr core; unsigned pad,pad_latched,pad_bit; } tiny;
static tiny model;
static void drive(avr_t *a,char port,unsigned bit,unsigned value)
{ emu_avr_drive(a,port=='B'?1:0,bit,value!=0); }
static unsigned readpin(avr_t *a,char port,unsigned bit)
{ return (a->data[port=='B'?0x36:0x39]>>bit)&1; }
static void controller_edge(void *context,unsigned port,uint8_t before,uint8_t after)
{
    tiny *m=context; unsigned rising=after&~before;
    if(port) return;
    if(rising&1) { m->pad_latched=m->pad; m->pad_bit=0; }
    else if(rising&2) { if(m->pad_bit<16) ++m->pad_bit; }
    else return;
    drive(&m->core,'A',2,((m->pad_latched>>m->pad_bit)&1)^1);
}
static void avr_init(avr_t *a)
{ emu_avr_init(a); a->pins_changed=controller_edge; a->context=&model; }
static void avr_terminate(avr_t *a) { (void)a; }
static void run(avr_t *a,unsigned count)
{
    uint64_t end=a->cycle+count;
    while(a->cycle<end) if(emu_avr_step(a)!=EMU_OK) {
        fprintf(stderr,"AVR fault %u PC=%04x opcode=%02x%02x cycle=%llu\n",a->fault,a->pc*2,
            a->flash[a->pc*2+1],a->flash[a->pc*2],(unsigned long long)a->cycle); exit(1);
    }
}
