/* Optional simavr fixture for ATtiny861A GPIO and shared PCINT vector.
 * Register map: Atmel 8197C-AVR-05/11, sections 9, 10 and register summary.
 * See docs/ADAPTER_FIRMWARE.md for dependency and coverage. */
#include "sim_avr.h"
#include "sim_io.h"
#include "sim_irq.h"
#include "sim_interrupts.h"
#include "avr_ioport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "adapter_protocol.h"

typedef struct {
    avr_t core;
    avr_ioport_t a,b;
    avr_int_vector_t pcint;
    unsigned pad, pad_bit;
} tiny;
typedef struct {tiny *m; unsigned group,bit,last;} pin_context;
static pin_context pins[16];
static void drive(avr_t *a,char port,unsigned bit,unsigned value);

static void controller_edge(avr_irq_t *irq,uint32_t value,void *context)
{
    tiny *model=context;
    if (!(value&1)) return;
    if (irq->irq==0) model->pad_bit=0;
    else if (model->pad_bit<16) ++model->pad_bit;
    drive(&model->core,'A',2,((model->pad >> model->pad_bit)&1)^1);
}
static void change(avr_irq_t *irq,uint32_t value,void *context)
{
    pin_context *p=context; avr_t *a=&p->m->core; unsigned level=value&1;
    (void)irq;
    if(level!=p->last && (a->data[p->group?0x42:0x43]&(1u<<p->bit)))
        if(a->data[0x5b]&(p->group?(p->bit<4?0x10:0x20):0x20))
            avr_raise_interrupt(a,&p->m->pcint);
    p->last=level;
}
static void init(avr_t *a)
{
    tiny *m=(tiny *)a;
    avr_ioport_init(a,&m->a); avr_ioport_init(a,&m->b);
    avr_register_vector(a,&m->pcint);
    for(unsigned group=0;group<2;++group) for(unsigned bit=0;bit<8;++bit) {
        pin_context *p=&pins[group*8+bit]; *p=(pin_context){m,group,bit,0};
        avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ(group?'B':'A'),bit),change,p);
    }
    avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('A'),0),controller_edge,m);
    avr_irq_register_notify(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ('A'),1),controller_edge,m);
}
static tiny model={
    .core={.mmcu="attiny861a",.ioend=0x5f,.ramend=0x25f,.flashend=0x1fff,
        .e2end=0x1ff,.vector_size=2,.frequency=8000000,.init=init},
    .a={.name='A',.r_port=0x3b,.r_ddr=0x3a,.r_pin=0x39},
    .b={.name='B',.r_port=0x38,.r_ddr=0x37,.r_pin=0x36},
    .pcint={.vector=2,.enable={.reg=0x5b,.bit=4,.mask=3},.raised={.reg=0x5a,.bit=5,.mask=1}}
};
static void run(avr_t *a,unsigned count)
{
    avr_cycle_count_t until=a->cycle+count;
    while(a->cycle<until) if(avr_run(a)!=cpu_Running) {
        fprintf(stderr,"AVR stopped pc=%x cycle=%llu\n",a->pc,(unsigned long long)a->cycle);exit(1);
    }
}
static void drive(avr_t *a,char port,unsigned bit,unsigned value)
{
    tiny *m=(tiny *)a; avr_ioport_t *p=port=='A'?&m->a:&m->b;
    p->external.pull_mask|=1u<<bit;
    p->external.pull_value=(p->external.pull_value&~(1u<<bit))|(value<<bit);
    avr_raise_irq(avr_io_getirq(a,AVR_IOCTL_IOPORT_GETIRQ(port),bit),value);
}
static unsigned readpin(avr_t *a,char port,unsigned bit)
{
    avr_ioport_state_t state={0}; avr_ioctl(a,AVR_IOCTL_IOPORT_GETSTATE(port),&state);
    return (state.pin>>bit)&1;
}
static uint32_t message(avr_t *a)
{
    uint32_t value=0; drive(a,'B',0,1);run(a,300);
    value=readpin(a,'B',2);
    for(unsigned bit=1;bit<32;++bit) {
        drive(a,'B',1,1);run(a,300);value|=readpin(a,'B',2)<<bit;
        drive(a,'B',1,0);run(a,300);
    }
    drive(a,'B',1,1);run(a,300);drive(a,'B',1,0);run(a,300);
    drive(a,'B',0,0);run(a,300);
    return value;
}
static void keyboard_byte(avr_t *a,unsigned data,unsigned bad)
{
    unsigned parity=1;
    for(unsigned bit=0;bit<11;++bit) {
        unsigned value;
        if(bit==0)value=0;else if(bit==10)value=1;
        else if(bit==9)value=parity^bad;else {value=(data>>(bit-1))&1;parity^=value;}
        drive(a,'B',5,value);run(a,300);drive(a,'B',4,0);run(a,300);drive(a,'B',4,1);run(a,300);
    }
    drive(a,'B',5,1);run(a,10000);
}
static uint32_t packet(unsigned type,unsigned device,unsigned low,unsigned high)
{
    return type | (device<<8) | (low<<16) | ((uint32_t)high<<24);
}

static void expect(avr_t *a,uint32_t wanted)
{
    if (!readpin(a,'B',3)) {
        fprintf(stderr,"Firmware did not assert READY for %08x\n",wanted);
        exit(1);
    }
    uint32_t actual=message(a);
    if (actual!=wanted) {
        fprintf(stderr,"Firmware packet %08x, expected %08x\n",actual,wanted);
        exit(1);
    }
}

static void drain(avr_t *a)
{
    for(unsigned i=0;i<32 && readpin(a,'B',3);++i) {
        if (!message(a)) break;
    }
    if (readpin(a,'B',3)) {
        fputs("Firmware READY stayed asserted after draining\n",stderr);
        exit(1);
    }
}

int main(int argc,char **argv)
{
    if (argc!=2) {
        fputs("Usage: adapter-test firmware.bin\n",stderr);
        return 2;
    }
    uint8_t flash[8193];
    FILE *f=fopen(argv[1],"rb");
    if (!f) { perror(argv[1]); return 2; }
    size_t n=fread(flash,1,sizeof flash,f);
    int failed=ferror(f);
    if (fclose(f)!=0 || failed || !n || n>8192 || n%2) {
        fputs("Invalid ATtiny861A flash image\n",stderr);
        return 2;
    }
    avr_t *a=&model.core;
    avr_init(a);
    a->log=0;
    memcpy(a->flash,flash,n);
    drive(a,'B',0,0); drive(a,'B',1,0);
    drive(a,'B',4,1); drive(a,'B',5,1);
    for(unsigned bit=2;bit<8;++bit) drive(a,'A',bit,1);
    run(a,6000000);
    drain(a);
    keyboard_byte(a,0x1c,0);
    expect(a,packet(ADAPT_MSG_KEY_DOWN,ADAPT_DEV_KEYBOARD,0x1c,0));
    expect(a,packet(ADAPT_MSG_KEY_CHAR,ADAPT_DEV_KEYBOARD,'a',0));
    keyboard_byte(a,0xf0,0);
    keyboard_byte(a,0x1c,0);
    expect(a,packet(ADAPT_MSG_KEY_UP,ADAPT_DEV_KEYBOARD,0x1c,0));
    keyboard_byte(a,0x32,1);
    expect(a,packet(ADAPT_MSG_STATUS,ADAPT_DEV_KEYBOARD,ADAPT_STATUS_PS2_RX_ERROR,1));
    drain(a);
    keyboard_byte(a,0x32,0);
    expect(a,packet(ADAPT_MSG_KEY_DOWN,ADAPT_DEV_KEYBOARD,0x32,0));
    expect(a,packet(ADAPT_MSG_KEY_CHAR,ADAPT_DEV_KEYBOARD,'b',0));
    drain(a);
    model.pad=0x0841;
    run(a,150000);
    expect(a,packet(ADAPT_MSG_SNES_STATE,ADAPT_DEV_SNES1,0x41,0x08));
    model.pad=0;
    run(a,150000);
    expect(a,packet(ADAPT_MSG_SNES_STATE,ADAPT_DEV_SNES1,0,0));
    puts("PASS: ATtiny861A firmware PS/2 make/break, parity recovery, SNES press/release and host transfer");
    avr_terminate(a);
    return 0;
}
