/* Optional simavr fixture for ATtiny861A GPIO and shared PCINT vector.
 * Register map: Atmel 8197C-AVR-05/11, sections 9, 10 and register summary.
 * See docs/ADAPTER_FIRMWARE.md for dependency and coverage. */
#ifdef JRE8EMU_AVR_FIXTURE
#include "native_avr_fixture.h"
#else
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
    unsigned pad, pad_latched, pad_bit;
} tiny;
typedef struct {tiny *m; unsigned group,bit,last;} pin_context;
static pin_context pins[16];
static void drive(avr_t *a,char port,unsigned bit,unsigned value);

static void controller_edge(avr_irq_t *irq,uint32_t value,void *context)
{
    tiny *model=context;
    if (!(value&1)) return;
    if (irq->irq==0) {
        model->pad_latched=model->pad;
        model->pad_bit=0;
    } else if (model->pad_bit<16) ++model->pad_bit;
    drive(&model->core,'A',2,((model->pad_latched >> model->pad_bit)&1)^1);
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
#endif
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
static void ps2_byte(avr_t *a,char port,unsigned clock,unsigned data_pin,unsigned data,unsigned bad)
{
    unsigned parity=1;
    for(unsigned bit=0;bit<11;++bit) {
        unsigned value;
        if(bit==0)value=0;else if(bit==10)value=1;
        else if(bit==9)value=parity^bad;else {value=(data>>(bit-1))&1;parity^=value;}
        drive(a,port,data_pin,value);run(a,300);
        drive(a,port,clock,0);run(a,300);drive(a,port,clock,1);run(a,300);
    }
    drive(a,port,data_pin,1);run(a,300);
}

static void keyboard_byte(avr_t *a,unsigned data,unsigned bad)
{
    ps2_byte(a,'B',4,5,data,bad);
    run(a,10000);
}

/* Wait for the AVR to release clock while holding data low. Drive the clock
 * for the device side, then acknowledge and send the reply as a PS/2 frame. */
static unsigned mouse_command(avr_t *a)
{
    avr_cycle_count_t limit=a->cycle+6000000;
    unsigned command=0,parity=1;
    while((a->data[0x3a]&0xc0)!=0x80) {
        if(a->cycle>=limit) { fputs("No PS/2 mouse request\n",stderr); exit(1); }
        run(a,16);
    }
    for(unsigned bit=0;bit<10;++bit) {
        drive(a,'A',6,0); run(a,300);
        unsigned value=readpin(a,'A',7);
        if(bit<8) { command|=value<<bit; parity^=value; }
        else if(value!=(bit==8?parity:1)) {
            fputs("Invalid mouse command framing from AVR\n",stderr);
            exit(1);
        }
        drive(a,'A',6,1); run(a,300);
    }
    drive(a,'A',7,0); drive(a,'A',6,0); run(a,300);
    drive(a,'A',6,1); run(a,300); drive(a,'A',7,1);
    ps2_byte(a,'A',6,7,0xfa,0);
    return command;
}

static void expect_mouse_command(avr_t *a,unsigned expected)
{
    unsigned command=mouse_command(a);
    if(command!=expected) {
        fprintf(stderr,"PS/2 mouse command %02x, expected %02x\n",command,expected);
        exit(1);
    }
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
    for(unsigned i=0;i<32;++i) {
        /* A resynchronization packet may be prepared only after the next
         * foreground SNES poll, even after READY briefly went low. */
        run(a,50000);
        if (!readpin(a,'B',3)) return;
        (void)message(a);
    }
    fputs("Firmware produced too many packets while draining\n",stderr);
    exit(1);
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
#ifndef JRE8EMU_AVR_FIXTURE
    a->log=0;
#endif
    memcpy(a->flash,flash,n);
    drive(a,'B',0,0); drive(a,'B',1,0);
    drive(a,'B',4,1); drive(a,'B',5,1);
    for(unsigned bit=2;bit<8;++bit) drive(a,'A',bit,1);
    expect_mouse_command(a,0xf6);
    unsigned next_command=mouse_command(a);
    unsigned mouse_id=0;
    if(next_command==0xf3) {
        static const unsigned negotiation[]={200,0xf3,100,0xf3,80,0xf2};
        for(unsigned i=0;i<sizeof negotiation/sizeof *negotiation;++i)
            expect_mouse_command(a,negotiation[i]);
        mouse_id=3;
        ps2_byte(a,'A',6,7,mouse_id,0);
        expect_mouse_command(a,0xf4);
    } else if(next_command!=0xf4) {
        fprintf(stderr,"Unexpected mouse startup command %02x\n",next_command);
        return 1;
    }
    run(a,50000);
    expect(a,packet(ADAPT_MSG_STATUS,ADAPT_DEV_MOUSE,0xfa,mouse_id));
    ps2_byte(a,'A',6,7,0x29,0); /* Left button, positive X, negative Y. */
    ps2_byte(a,'A',6,7,3,0);
    ps2_byte(a,'A',6,7,0xfe,0);
    if(mouse_id) ps2_byte(a,'A',6,7,0xff,0);
    run(a,50000);
    expect(a,packet(ADAPT_MSG_MOUSE_BTN,ADAPT_DEV_MOUSE,1,0));
    expect(a,packet(ADAPT_MSG_MOUSE_MOVE,ADAPT_DEV_MOUSE,3,0xfe));
    if(mouse_id) expect(a,packet(ADAPT_MSG_MOUSE_WHEEL,ADAPT_DEV_MOUSE,0xff,0));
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
    puts("PASS: ATtiny861A PS/2 keyboard, mouse negotiation/motion, SNES and host transfer");
    avr_terminate(a);
    return 0;
}
