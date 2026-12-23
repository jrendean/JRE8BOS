#include "jre8emu/runner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)

typedef struct { emu_cpu_cycle rows[2048]; unsigned count; } capture;
static void record(void *context,const emu_cpu_cycle *cycle,emu_result result)
{
    capture *log=context;
    CHECK(result==EMU_OK || result==EMU_UNIMPLEMENTED);
    CHECK(log->count<2048); log->rows[log->count++]=*cycle;
}
static emu_machine *machine(const uint8_t *program,size_t count)
{
    emu_machine *m=malloc(sizeof *m); CHECK(m!=NULL);
    emu_machine_init(m,emu_board_find("z80")); memcpy(m->rom,program,count); return m;
}
static void release(emu_runner *r,emu_machine *m)
{ emu_runner_destroy(r); emu_machine_destroy(m); free(m); }

static void test_bus_wait_halt(void)
{
    static const uint8_t program[]={
        0x3e,0xa5,0xd3,0x27,0xdb,0x27, /* SCR using A as upper I/O address. */
        0x01,0x20,0x00,0xed,0x78, /* IN A,(C), one actual FIFO pop. */
        0x32,0x00,0x80,0x76
    };
    emu_machine *m=machine(program,sizeof program); emu_runner r; capture log={0};
    unsigned i,reads=0,writes=0,refresh=0,halt=0;
    m->uart.fcr=1; m->uart.lcr=3; m->uart.rx_count=2;
    m->uart.rx[0]=(emu_uart_byte){0x5a,0}; m->uart.rx[1]=(emu_uart_byte){0xb7,0};
    CHECK(emu_runner_init(&r,m,4000000)==EMU_OK); r.trace=record; r.trace_context=&log;
    CHECK(emu_runner_cycles(&r,1)==EMU_OK);
    CHECK(r.last.active && r.last.sync && r.last.bus.address==0 && r.last.bus.tick==250);
    r.inputs.stall=true;
    CHECK(emu_runner_cycles(&r,20)==EMU_OK);
    CHECK(m->uart.rx_count==2 && emu_cpu_inspect(r.cpu).pc==1);
    r.inputs.stall=false;
    CHECK(emu_runner_cycles(&r,300)==EMU_OK);
    CHECK(m->ram[0x8000]==0x5a && m->uart.rx_count==1 && emu_uart_peek(&m->uart,0)==0xb7);
    CHECK(emu_cpu_inspect(r.cpu).waiting && emu_cpu_inspect(r.cpu).bc==0x20);
    for(i=0;i<log.count;++i) {
        const emu_cpu_cycle *c=&log.rows[i];
        if(c->signals&EMU_CPU_REFRESH) { ++refresh; CHECK(!c->active); }
        if(c->signals&EMU_CPU_HALT) ++halt;
        if(c->active && c->bus.space==EMU_IO) {
            if(c->bus.direction==EMU_WRITE) { ++writes; CHECK(c->bus.address==0xa527); }
            else { ++reads; CHECK(c->bus.address==0xa527 || c->bus.address==0x0020); }
        }
    }
    CHECK(reads==2 && writes==1 && refresh>10 && halt>10);
    r.inputs.reset=true; CHECK(emu_runner_cycles(&r,4)==EMU_OK);
    CHECK(emu_cpu_inspect(r.cpu).pc==0 && (r.last.signals&EMU_CPU_RESET));
    r.inputs.reset=false; CHECK(emu_runner_cycles(&r,1)==EMU_OK);
    CHECK(r.last.active && r.last.bus.address==0);
    release(&r,m);
}

static void test_prefix_and_block(void)
{
    static const uint8_t program[]={
        0x31,0x00,0x90,
        0xdd,0x21,0x00,0x81, 0xdd,0x36,0x01,0x81, 0xdd,0xcb,0x01,0x06,
        0xfd,0x21,0x10,0x81, 0xfd,0x36,0x02,0x7f, 0xfd,0xcb,0x02,0x0e,
        0x21,0x00,0x82, 0x11,0x10,0x82, 0x01,0x03,0x00, 0xed,0xb0,
        0x3e,0x09,0xc6,0x09,0x27,0x32,0x30,0x82,0x76
    };
    emu_machine *m=machine(program,sizeof program); emu_runner r; emu_cpu_state state;
    m->ram[0x8200]=0x11; m->ram[0x8201]=0x22; m->ram[0x8202]=0x33;
    CHECK(emu_runner_init(&r,m,4000000)==EMU_OK);
    CHECK(emu_runner_cycles(&r,600)==EMU_OK); state=emu_cpu_inspect(r.cpu);
    CHECK(state.waiting && state.sp==0x9000 && state.ix==0x8100 && state.iy==0x8110);
    CHECK(m->ram[0x8101]==3 && m->ram[0x8112]==0xbf && m->ram[0x8230]==0x18);
    CHECK(state.bc==0 && memcmp(m->ram+0x8200,m->ram+0x8210,3)==0);
    release(&r,m);
}

static void test_banking(void)
{
    static const uint8_t program[]={
        0x3e,0x7f,0xd3,0x00, 0x3e,0xaa,0x32,0x00,0x40,
        0x3e,0x41,0xd3,0x00, 0x3e,0x55,0x32,0x00,0x40,
        0x3e,0x7f,0xd3,0x00, 0x3a,0x00,0x40,0x32,0x00,0x80,
        0x3e,0x00,0xd3,0x00, 0x3a,0x00,0x00,0x32,0x01,0x80,0x76
    };
    emu_machine *m=machine(program,sizeof program); emu_runner r;
    memcpy(m->ram,program,sizeof program); /* Stage0-style code survival after reclaim. */
    CHECK(emu_runner_init(&r,m,4000000)==EMU_OK);
    CHECK(emu_runner_cycles(&r,600)==EMU_OK);
    CHECK(m->mmu.rom_disabled && !m->mmu.bank_enabled);
    CHECK(m->ram[0x7c000]==0xaa && m->ram[0]==0x55);
    CHECK(m->ram[0x8000]==0xaa && m->ram[0x8001]==0x55);
    release(&r,m);
}

typedef struct { emu_runner *runner; unsigned count; uint8_t byte; } ack_source;
static emu_result acknowledge(void *context,emu_tick tick,uint8_t *data)
{
    ack_source *source=context;
    CHECK(tick==source->runner->machine->now);
    ++source->count; source->runner->inputs.irq=false; *data=source->byte; return EMU_OK;
}
static void test_interrupt_modes(void)
{
    unsigned mode;
    for(mode=0;mode<3;++mode) {
        uint8_t program[]={0x31,0x00,0x90,0xed,0x46,0x3e,0x80,0xed,0x47,0xfb,0x76,0x18,0xfe};
        const uint8_t handler[]={0x3e,0x42,0x32,0x00,0x80,0xed,0x4d};
        emu_machine *m; emu_runner r; capture log={0}; ack_source source;
        unsigned i; bool fetched_after_ei=false,acked=false;
        program[4]=mode==0?0x46:mode==1?0x56:0x5e;
        m=machine(program,sizeof program);
        memcpy(m->rom+(mode==2?0x100:0x38),handler,sizeof handler);
        m->ram[0x8010]=0; m->ram[0x8011]=1;
        CHECK(emu_runner_init(&r,m,4000000)==EMU_OK);
        source=(ack_source){&r,0,mode==2?0x10:0xff};
        r.int_ack=acknowledge; r.int_ack_context=&source;
        r.trace=record; r.trace_context=&log; r.inputs.irq=true;
        CHECK(emu_runner_cycles(&r,300)==EMU_OK);
        CHECK(source.count==1 && m->ram[0x8000]==0x42 && emu_cpu_inspect(r.cpu).sp==0x9000);
        CHECK(emu_cpu_inspect(r.cpu).im==mode && !m->mmu.rom_disabled);
        for(i=0;i<log.count;++i) {
            if(log.rows[i].sync && log.rows[i].bus.address==10) fetched_after_ei=true;
            if(log.rows[i].signals&EMU_CPU_INT_ACK) { CHECK(fetched_after_ei); acked=true; }
        }
        CHECK(acked); release(&r,m);
    }
    { /* No implicit floating interrupt vector or accidental normal I/O access. */
        const uint8_t program[]={0xfb,0x00,0x76};
        emu_machine *m=machine(program,sizeof program); emu_runner r;
        CHECK(emu_runner_init(&r,m,4000000)==EMU_OK); r.inputs.irq=true;
        CHECK(emu_runner_cycles(&r,100)==EMU_UNIMPLEMENTED);
        CHECK(r.last.signals&EMU_CPU_INT_ACK); release(&r,m);
    }
}

static void test_nmi(void)
{
    static const uint8_t program[]={0x31,0x00,0x90,0x76,0x18,0xfe};
    static const uint8_t handler[]={0x21,0x01,0x80,0x34,0xed,0x45};
    emu_machine *m=machine(program,sizeof program); emu_runner r;
    memcpy(m->rom+0x66,handler,sizeof handler);
    CHECK(emu_runner_init(&r,m,4000000)==EMU_OK);
    CHECK(emu_runner_cycles(&r,40)==EMU_OK && emu_cpu_inspect(r.cpu).waiting);
    r.inputs.nmi=true; CHECK(emu_runner_cycles(&r,200)==EMU_OK);
    CHECK(m->ram[0x8001]==1 && emu_cpu_inspect(r.cpu).sp==0x9000);
    r.inputs.nmi=false; CHECK(emu_runner_cycles(&r,20)==EMU_OK);
    r.inputs.nmi=true; CHECK(emu_runner_cycles(&r,200)==EMU_OK);
    CHECK(m->ram[0x8001]==2); release(&r,m);
}
static void test_board_flag_history(void)
{
    /* Z84C0010PEG board, 2026-12-22: POP AF followed by SCF/CCF,
     * with no prefix, DD or FD. Expected bytes are physical observations. */
    unsigned op,prefix,carry;
    for(op=0;op<2;++op) for(prefix=0;prefix<3;++prefix) for(carry=0;carry<2;++carry) {
        uint8_t code[32]={0x31,0x00,0x90,0x21,(uint8_t)(0x28+carry),0x00,0xe5,0xf1};
        size_t n=8; emu_machine *m; emu_runner r;
        if(prefix) code[n++]=(uint8_t)(prefix==1?0xdd:0xfd);
        code[n++]=(uint8_t)(op?0x3f:0x37);
        code[n++]=0xf5; code[n++]=0xe1;
        code[n++]=0x22; code[n++]=0x00; code[n++]=0x82; code[n++]=0x76;
        m=machine(code,n); CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
        CHECK(emu_runner_cycles(&r,150)==EMU_OK && emu_cpu_inspect(r.cpu).waiting);
        CHECK(m->ram[0x8200]==(op&&carry?0x38:0x29) && m->ram[0x8201]==0);
        release(&r,m);
    }
}
int main(void)
{
    CHECK(emu_cpu_create((emu_board_id)99)==NULL);
    test_bus_wait_halt(); test_prefix_and_block(); test_banking(); test_interrupt_modes(); test_nmi();
    test_board_flag_history();
    puts("PASS: Z80 I/O aliases/FIFO read count, M1/refresh/WAIT/HALT/reset, prefixes/LDIR/DAA, MMU, IM0/1/2/EI/NMI");
    return 0;
}
