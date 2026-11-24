#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); exit(1); \
} } while (0)

typedef struct {
    emu_scheduler *scheduler;
    int id, label;
    int *log;
    unsigned *count;
    emu_result result;
} scheduled_test;

static emu_result record_event(void *context, emu_tick tick)
{
    scheduled_test *event = context;
    CHECK(tick == event->scheduler->now);
    event->log[(*event->count)++] = event->label;
    CHECK(emu_scheduler_arm(event->scheduler, event->id, tick) == EMU_BAD_TIME);
    CHECK(emu_scheduler_run(event->scheduler, tick) == EMU_INVALID);
    return event->result;
}

static void test_scheduler(void)
{
    emu_scheduler s;
    int log[8] = {0};
    unsigned count = 0, i;
    scheduled_test events[3];
    emu_scheduler_init(&s);
    for (i = 0; i < 3; ++i) {
        events[i] = (scheduled_test){ &s, 0, (int)i, log, &count, EMU_OK };
        events[i].id = emu_scheduler_add(&s, i ? 10 : 20, record_event, &events[i]);
        CHECK(events[i].id == (int)i);
        CHECK(emu_scheduler_arm(&s, (int)i, 5) == EMU_OK);
    }
    CHECK(emu_scheduler_run(&s, 4) == EMU_OK && count == 0);
    CHECK(emu_scheduler_run(&s, 5) == EMU_OK && count == 3);
    CHECK(log[0] == 1 && log[1] == 2 && log[2] == 0);
    CHECK(emu_scheduler_arm(&s, 0, 4) == EMU_BAD_TIME);
    CHECK(emu_scheduler_arm(&s, -1, 6) == EMU_INVALID);
    CHECK(emu_scheduler_run(&s, 4) == EMU_BAD_TIME);
    events[0].result = EMU_UNIMPLEMENTED;
    CHECK(emu_scheduler_arm(&s, 0, 6) == EMU_OK);
    CHECK(emu_scheduler_arm(&s, 1, 7) == EMU_OK);
    CHECK(emu_scheduler_run(&s, 10) == EMU_UNIMPLEMENTED);
    CHECK(s.now == 6 && count == 4 && s.events[1].armed);
    CHECK(emu_scheduler_run(&s, 10) == EMU_OK && count == 5);
    CHECK(emu_scheduler_add(&s, 0, NULL, NULL) == -1);
    while (s.count < EMU_EVENT_CAPACITY)
        CHECK(emu_scheduler_add(&s, 0, record_event, &events[0]) >= 0);
    CHECK(emu_scheduler_add(&s, 0, record_event, &events[0]) == -1);
}

static void test_clock(void)
{
    emu_clock c;
    unsigned i;
    CHECK(emu_clock_init(&c, 0, 1, 0) == EMU_INVALID);
    CHECK(emu_clock_init(&c, 0, 1, 2) == EMU_INVALID);
    CHECK(emu_clock_init(&c, 0, EMU_TICKS_PER_SECOND, 3000000) == EMU_OK);
    for (i = 0; i < 3000000; ++i) CHECK(emu_clock_next(&c) == EMU_OK);
    CHECK(c.next == EMU_TICKS_PER_SECOND && c.remainder == 0);
    CHECK(emu_clock_init(&c, UINT64_MAX - 1, 3, 2) == EMU_OK);
    CHECK(emu_clock_next(&c) == EMU_OK && c.next == UINT64_MAX);
    CHECK(emu_clock_next(&c) == EMU_OVERFLOW);
    CHECK(c.next == UINT64_MAX && c.remainder == 1);
    CHECK(emu_clock_init(&c, 0, UINT64_MAX, UINT64_MAX - 1) == EMU_OK);
    CHECK(emu_clock_next(&c) == EMU_OK && c.next == 1);
}

typedef struct {
    emu_cpu_cycle cycles[256];
    emu_result results[256];
    unsigned count;
} trace_log;

static void capture(void *context, const emu_cpu_cycle *cycle, emu_result result)
{
    trace_log *log = context;
    CHECK(log->count < 256);
    log->cycles[log->count] = *cycle;
    log->results[log->count++] = result;
}

static emu_machine *new_machine(void)
{
    emu_machine *m = malloc(sizeof *m);
    CHECK(m != NULL);
    emu_machine_init(m, emu_board_find("6502"));
    m->rom[0x7ffc] = 0;
    m->rom[0x7ffd] = 0x80;
    return m;
}

static void test_cpu(void)
{
    /* Reset/CMOS bus sequences and BCD results specified independently of core.
     * No assembler required. This is a small integration fixture, not full
     * instruction conformance or hardware-capture verification. */
    static const uint8_t program[] = {
        0xa9,0x41, 0x8d,0x00,0xfe, /* Enable bank 0, reclaim ROM. */
        0xa9,0x55, 0x8d,0x00,0x40, 0xee,0x00,0x40, /* Store, INC. */
        0xa2,0x01, 0xbd,0xff,0x40, /* LDA crosses a page. */
        0xf8,0x18,0xa9,0x99,0x69,0x01,0xd8, /* Decimal 99+1. */
        0x85,0x10,0xcb /* Store zero, WAI. */
    };
    static const uint16_t reset_addresses[] = {
        0x0000,0x0100,0x01ff,0x01fe,0xfffc,0xfffd,0x8000
    };
    emu_machine *m = new_machine();
    emu_runner r;
    emu_cpu_state state;
    trace_log log = {0};
    unsigned i, rmw_reads = 0, writes = 0;
    bool page_cross = false;
    memcpy(m->rom, program, sizeof program);
    /* Continue from identical RAM after reclaim, as real stage0 must arrange. */
    memcpy(m->ram + 0x8000, m->rom, EMU_ROM_SIZE);
    CHECK(emu_runner_init(&r, m, 3000000) == EMU_OK);
    r.trace = capture; r.trace_context = &log;
    CHECK(emu_runner_cycles(&r, 7) == EMU_OK);
    for (i = 0; i < 7; ++i) {
        CHECK(log.cycles[i].bus.address == reset_addresses[i]);
        CHECK(log.cycles[i].bus.direction == EMU_READ);
        CHECK(log.cycles[i].bus.tick == ((uint64_t)(i + 1) * 1000) / 3);
    }
    CHECK(log.cycles[6].sync);
    state = emu_cpu_inspect(r.cpu);
    CHECK(state.pc == 0x8000 && state.s == 0xfd && (state.p & 4));
    CHECK(emu_runner_cycles(&r, 70) == EMU_OK);
    CHECK(m->mmu.rom_disabled && m->mmu.bank_enabled && m->mmu.bank == 0);
    CHECK(m->ram[0] == 0x56 && m->ram[0x10] == 0);
    state = emu_cpu_inspect(r.cpu);
    CHECK(state.waiting && state.a == 0 && (state.p & 3) == 3);
    for (i = 0; i < log.count; ++i) {
        if (log.cycles[i].sync && log.cycles[i].bus.address == 0x800f) {
            CHECK(i + 5 < log.count);
            CHECK(log.cycles[i+1].bus.address == 0x8010);
            CHECK(log.cycles[i+2].bus.address == 0x8011);
            CHECK(log.cycles[i+3].bus.address == 0x8011);
            CHECK(log.cycles[i+4].bus.address == 0x4100);
            CHECK(log.cycles[i+5].sync && log.cycles[i+5].bus.address == 0x8012);
            page_cross = true;
        }
        if (log.cycles[i].active && log.cycles[i].bus.address == 0x4000) {
            if (log.cycles[i].bus.direction == EMU_WRITE) ++writes;
            else ++rmw_reads;
        }
    }
    CHECK(writes == 2 && rmw_reads == 2); /* CMOS INC: read/read/write. */
    CHECK(page_cross);
    CHECK(!log.cycles[log.count - 1].active); /* WAI doesn't reread a device. */
    CHECK(m->now == (UINT64_C(77) * 1000) / 3);
    emu_runner_destroy(&r);
    free(m);
}

static void test_stalled_device_read(void)
{
    static const uint8_t program[] = { 0xad,0x20,0xfe,0x85,0x10,0xcb };
    emu_machine *m = new_machine();
    emu_runner r;
    unsigned cycles;
    memcpy(m->rom, program, sizeof program);
    m->uart.fcr = 1; m->uart.lcr = 3;
    m->uart.rx_count = 2;
    m->uart.rx[0].data = 0x5a; m->uart.rx[1].data = 0xb7;
    CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
    for (cycles = 0; cycles < 20; ++cycles) {
        CHECK(emu_runner_cycles(&r, 1) == EMU_OK);
        if (r.last.active && r.last.bus.address == 0xfe20) break;
    }
    CHECK(cycles < 20 && m->uart.rx_count == 1);
    r.inputs.stall = true;
    CHECK(emu_runner_cycles(&r, 20) == EMU_OK);
    CHECK(!r.last.active && (r.last.signals & EMU_CPU_STALL));
    CHECK(m->uart.rx_count == 1);
    r.inputs.stall = false;
    CHECK(emu_runner_cycles(&r, 20) == EMU_OK);
    CHECK(m->ram[0x10] == 0x5a && m->uart.rx_count == 1);
    CHECK(emu_cpu_inspect(r.cpu).waiting);
    emu_runner_destroy(&r); free(m);
}

static void test_fault_and_stop(void)
{
    emu_machine *m = new_machine();
    emu_runner r;
    emu_cpu_state state;
    trace_log log = {0};
    m->rom[0] = 0xad; m->rom[1] = 0x7d; m->rom[2] = 0xfe; /* LDA write-only audio FIFO: read policy unimplemented. */
    CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
    r.trace = capture; r.trace_context = &log;
    CHECK(emu_runner_cycles(&r, 50) == EMU_UNIMPLEMENTED);
    CHECK(r.last.bus.address == 0xfe7d && r.faulted && log.count == 10);
    CHECK(log.results[9] == EMU_UNIMPLEMENTED);
    CHECK(emu_runner_cycles(&r, 1) == EMU_INVALID);
    emu_runner_destroy(&r);

    emu_machine_init(m, emu_board_find("6502"));
    m->rom[0x7ffc] = 0;
    m->rom[0x7ffd] = 0x80;
    m->rom[0] = 0xdb; /* STP: IRQ cannot restart it. */
    CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
    CHECK(emu_runner_cycles(&r, 20) == EMU_OK);
    state = emu_cpu_inspect(r.cpu);
    CHECK(state.stopped && !r.last.active);
    r.inputs.irq = true;
    CHECK(emu_runner_cycles(&r, 10) == EMU_OK);
    CHECK(emu_cpu_inspect(r.cpu).stopped && !r.last.active);
    emu_runner_destroy(&r);
    CHECK(emu_runner_init(&r, m, 0) == EMU_INVALID);
    emu_machine_init(m, emu_board_find("z80"));
    CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
    emu_runner_destroy(&r);
    free(m);
}

static void test_interrupts(void)
{
    emu_machine *m = new_machine();
    emu_runner r;
    m->rom[0] = 0x58; /* CLI, then BRA to itself. */
    m->rom[1] = 0x80; m->rom[2] = 0xfe;
    m->rom[0x1000] = 0xe6; m->rom[0x1001] = 0x40; m->rom[0x1002] = 0x40;
    m->rom[0x1100] = 0xe6; m->rom[0x1101] = 0x41; m->rom[0x1102] = 0x40;
    m->rom[0x7ffa] = 0; m->rom[0x7ffb] = 0x90;
    m->rom[0x7ffe] = 0; m->rom[0x7fff] = 0x91;
    CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
    CHECK(emu_runner_cycles(&r, 20) == EMU_OK);
    r.inputs.nmi = true;
    CHECK(emu_runner_cycles(&r, 100) == EMU_OK);
    CHECK(m->ram[0x40] == 1); /* Held NMI is edge-triggered. */
    r.inputs.nmi = false;
    CHECK(emu_runner_cycles(&r, 10) == EMU_OK);
    r.inputs.nmi = true;
    CHECK(emu_runner_cycles(&r, 100) == EMU_OK);
    CHECK(m->ram[0x40] == 2);
    r.inputs.nmi = false; r.inputs.irq = true;
    CHECK(emu_runner_cycles(&r, 100) == EMU_OK);
    CHECK(m->ram[0x41] > 1); /* Level IRQ retriggers after RTI. */
    r.inputs.irq = false;
    CHECK(emu_runner_cycles(&r, 30) == EMU_OK);
    CHECK(emu_cpu_inspect(r.cpu).s == 0xfd);
    emu_runner_destroy(&r);

    emu_machine_init(m, emu_board_find("6502"));
    m->rom[0x7ffc] = 0; m->rom[0x7ffd] = 0x80;
    m->rom[0] = 0xcb; m->rom[1] = 0xa9; m->rom[2] = 0x42; m->rom[3] = 0xdb;
    CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
    CHECK(emu_runner_cycles(&r, 20) == EMU_OK);
    CHECK(emu_cpu_inspect(r.cpu).waiting);
    r.inputs.irq = true; /* Masked IRQ wakes WAI without entering the vector. */
    CHECK(emu_runner_cycles(&r, 20) == EMU_OK);
    CHECK(emu_cpu_inspect(r.cpu).a == 0x42 && emu_cpu_inspect(r.cpu).stopped);
    emu_runner_destroy(&r);
    free(m);
}

static void test_bit_branch(void)
{
    unsigned scenario;
    for (scenario = 0; scenario < 3; ++scenario) {
        emu_machine *m = new_machine();
        emu_runner r;
        trace_log log = {0};
        unsigned i, next = 0;
        uint16_t start = scenario == 2 ? 0x80fc : 0x8000;
        uint16_t target = (uint16_t)(start + (scenario ? 5 : 3));
        unsigned offset = start - 0x8000u;
        m->rom[0x7ffc] = (uint8_t)start;
        m->rom[offset] = 0x0f; m->rom[offset+1] = 0x20; m->rom[offset+2] = 2;
        m->rom[offset+3] = 0xdb; m->rom[offset+5] = 0xdb;
        m->ram[0x20] = scenario ? 0 : 1;
        CHECK(emu_runner_init(&r, m, 1000000) == EMU_OK);
        r.trace = capture; r.trace_context = &log;
        CHECK(emu_runner_cycles(&r, 25) == EMU_OK);
        CHECK(log.cycles[6].sync && log.cycles[6].bus.address == start);
        for (i = 7; i < log.count; ++i) {
            if (log.cycles[i].active && log.cycles[i].bus.address == 0x20)
                CHECK(log.cycles[i].bus.direction == EMU_READ);
            if (log.cycles[i].sync && log.cycles[i].active) { next = i; break; }
        }
        CHECK(next == 11 + scenario); /* 5/6/7 cycles, no dummy write. */
        CHECK(log.cycles[next].bus.address == target);
        emu_runner_destroy(&r); free(m);
    }
}

static void test_files(void)
{
    const char *path = "jre8emu-runtime-rom-fixture.bin";
    emu_machine *m = new_machine();
    FILE *file;
    char text[256];
    size_t length;
    emu_cpu_cycle cycle = { { 1000, 0xfe23, EMU_MEMORY, EMU_WRITE, 0x80 }, true, false, 0 };
    file = fopen(path, "wbx");
    CHECK(file != NULL); /* Never overwrite a pre-existing test artifact. */
    CHECK(fwrite(m->rom, 1, EMU_ROM_SIZE, file) == EMU_ROM_SIZE);
    CHECK(fclose(file) == 0);
    m->rom[0x7ffd] = 0;
    CHECK(emu_rom_load(m, path) == EMU_OK && m->rom[0x7ffd] == 0x80);
    file = fopen(path, "ab");
    CHECK(file != NULL && fputc(0, file) != EOF && fclose(file) == 0);
    CHECK(emu_rom_load(m, path) == EMU_INVALID && m->rom[0x7ffd] == 0x80);
    CHECK(remove(path) == 0);
    file = fopen(path, "wbx");
    CHECK(file != NULL && fputc(0, file) != EOF && fclose(file) == 0);
    CHECK(emu_rom_load(m, path) == EMU_INVALID && m->rom[0x7ffd] == 0x80);
    CHECK(remove(path) == 0);
    CHECK(emu_rom_load(m, path) == EMU_IO_ERROR);
    free(m);

    file = tmpfile();
    CHECK(file != NULL);
    emu_trace_csv_header(file);
    emu_trace_csv(file, &cycle, EMU_UNIMPLEMENTED);
    CHECK(fflush(file) == 0 && fseek(file, 0, SEEK_SET) == 0);
    length = fread(text, 1, sizeof text - 1, file);
    text[length] = 0;
    CHECK(strcmp(text, "tick_ns,active,sync,space,direction,address,data,result,signals\n"
                       "1000,1,0,memory,write,FE23,80,unimplemented,00\n") == 0);
    CHECK(fclose(file) == 0);
}

int main(void)
{
    test_scheduler(); test_clock(); test_cpu(); test_fault_and_stop();
    test_interrupts(); test_bit_branch(); test_stalled_device_read(); test_files();
    puts("PASS: clocks/events, W65C02S reset/CMOS/BCD/IRQ/NMI/WAI/STP, device faults, ROM validation, CSV trace");
    return 0;
}
