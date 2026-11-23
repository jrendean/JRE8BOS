#include "jre8emu/machine.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
typedef struct { uint8_t bytes[64]; emu_tick times[64]; unsigned count; } capture;
static void output(void *context, emu_tick tick, uint8_t byte)
{
    capture *c = context;
    CHECK(c->count < 64); c->bytes[c->count] = byte; c->times[c->count++] = tick;
}
static void setup(emu_uart *u)
{
    emu_uart_init(u,1843200);
    CHECK(emu_uart_write(u,3,0x80)==EMU_OK);
    CHECK(emu_uart_write(u,0,3)==EMU_OK);
    CHECK(emu_uart_write(u,1,0)==EMU_OK);
    CHECK(emu_uart_peek(u,0)==3 && emu_uart_peek(u,1)==0);
    CHECK(emu_uart_write(u,3,3)==EMU_OK); /* 38400 baud, 8-N-1. */
}
static void test_transmit(void)
{
    emu_uart u; capture c={0}; unsigned i;
    setup(&u); u.output=output; u.output_context=&c;
    CHECK(emu_uart_read(&u,5)==0x60);
    CHECK(emu_uart_write(&u,1,2)==EMU_OK && emu_uart_irq(&u));
    CHECK((emu_uart_peek(&u,2)&15)==2 && emu_uart_irq(&u));
    CHECK((emu_uart_read(&u,2)&15)==2 && !emu_uart_irq(&u));
    CHECK(emu_uart_write(&u,0,'A')==EMU_OK);
    CHECK(emu_uart_read(&u,5)==0x20); /* THR empty but shift register busy. */
    CHECK(emu_uart_advance(&u,260415)==EMU_OK && c.count==0);
    CHECK(emu_uart_advance(&u,260416)==EMU_OK && c.count==1 && c.bytes[0]=='A');
    CHECK(emu_uart_read(&u,5)==0x60);
    emu_uart_reset(&u); CHECK(u.output==output && u.now==260416 && u.dll==0);
    setup(&u); c.count=0; u.output=output; u.output_context=&c;
    CHECK(emu_uart_write(&u,2,7)==EMU_OK);
    for(i=0;i<17;++i) CHECK(emu_uart_write(&u,0,(uint8_t)i)==EMU_OK);
    CHECK(u.tx_count==16 && u.tx_busy && !(emu_uart_read(&u,5)&0x20));
    CHECK(emu_uart_write(&u,0,99)==EMU_OK && u.dropped_tx==1);
    CHECK(emu_uart_advance(&u,5000000)==EMU_OK && c.count==17);
    for(i=0;i<17;++i) { CHECK(c.bytes[i]==i); CHECK(c.times[i]==((uint64_t)(i+1)*781250)/3); }
    CHECK(emu_uart_advance(&u,1)==EMU_BAD_TIME);
}
static void test_receive(void)
{
    emu_uart u; uint8_t bytes[17]; unsigned i;
    for(i=0;i<17;++i) bytes[i]=(uint8_t)(i+0x40);
    setup(&u); CHECK(emu_uart_write(&u,2,0x47)==EMU_OK); /* Trigger 4. */
    CHECK(emu_uart_write(&u,1,1)==EMU_OK);
    CHECK(emu_uart_queue_input(&u,bytes,4,1000000)==EMU_OK);
    CHECK(emu_uart_advance(&u,1260415)==EMU_OK && u.rx_count==0);
    CHECK(emu_uart_advance(&u,1260416)==EMU_OK && u.rx_count==1 && !emu_uart_irq(&u));
    CHECK(emu_uart_advance(&u,2041666)==EMU_OK && u.rx_count==4 && emu_uart_irq(&u));
    CHECK((emu_uart_read(&u,2)&15)==4);
    CHECK(emu_uart_peek(&u,0)==0x40 && u.rx_count==4);
    CHECK(emu_uart_read(&u,0)==0x40 && !emu_uart_irq(&u));
    CHECK(emu_uart_advance(&u,3083333)==EMU_OK && (emu_uart_read(&u,2)&15)==12);
    CHECK(emu_uart_read(&u,0)==0x41 && !emu_uart_irq(&u));
    setup(&u); CHECK(emu_uart_write(&u,2,7)==EMU_OK);
    CHECK(emu_uart_write(&u,1,5)==EMU_OK);
    CHECK(emu_uart_queue_input(&u,bytes,17,0)==EMU_OK);
    CHECK(emu_uart_advance(&u,5000000)==EMU_OK && u.rx_count==16);
    CHECK((emu_uart_peek(&u,2)&15)==6); /* Overrun outranks received data. */
    CHECK((emu_uart_peek(&u,5)&3)==3 && (emu_uart_read(&u,5)&3)==3);
    CHECK(!(emu_uart_peek(&u,5)&2));
    for(i=0;i<16;++i) CHECK(emu_uart_read(&u,0)==bytes[i]);
    CHECK(!(emu_uart_read(&u,5)&1));
}
static void test_loopback(void)
{
    emu_uart u; capture c={0};
    setup(&u); u.output=output; u.output_context=&c;
    CHECK(emu_uart_write(&u,1,8)==EMU_OK);
    CHECK(emu_uart_write(&u,4,0x1f)==EMU_OK);
    CHECK((emu_uart_peek(&u,6)&0xf0)==0xf0 && emu_uart_irq(&u));
    CHECK((emu_uart_read(&u,6)&0x0f)==0x0b && !emu_uart_irq(&u));
    CHECK(emu_uart_write(&u,0,'Z')==EMU_OK);
    CHECK(emu_uart_advance(&u,300000)==EMU_OK && c.count==0);
    CHECK(emu_uart_read(&u,0)=='Z');
    CHECK(emu_uart_write(&u,4,0x1b)==EMU_OK);
    CHECK(emu_uart_read(&u,6)&4); /* RI falling edge. */
    CHECK(emu_uart_write(&u,7,0xa5)==EMU_OK && emu_uart_read(&u,7)==0xa5);
}
static void test_board_aliases(void)
{
    unsigned board;
    for(board=0;board<2;++board) {
        emu_machine *m=malloc(sizeof *m); uint8_t value;
        emu_bus_access a={1,board?0xab3fu:0xfe3fu,board?EMU_IO:EMU_MEMORY,EMU_WRITE,0xa5};
        CHECK(m!=NULL); emu_machine_init(m,emu_board_find(board?"z80":"6502"));
        CHECK(emu_machine_access(m,&a)==EMU_OK);
        CHECK(emu_machine_peek(m,a.space,(uint16_t)(board?0xcd27:0xfe27),&value)==EMU_OK && value==0xa5);
        CHECK(m->now==1); free(m);
    }
}
int main(void)
{
    test_transmit(); test_receive(); test_loopback(); test_board_aliases();
    puts("PASS: UART DLAB/FIFOs/baud timing/THRE/TEMT/RX timeout/IRQ priority/overrun/loopback/aliases");
    return 0;
}
