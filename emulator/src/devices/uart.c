#include "jre8emu/uart.h"
#include <string.h>

static unsigned capacity(const emu_uart *u) { return (u->fcr & 1) ? 16u : 1u; }
static unsigned trigger(const emu_uart *u)
{
    static const unsigned levels[] = {1,4,8,14};
    return (u->fcr & 1) ? levels[u->fcr >> 6] : 1;
}

static uint64_t frame_period(const emu_uart *u)
{
    unsigned bits = 5u + (u->lcr & 3u);
    unsigned halves = 2u + 2u * bits + ((u->lcr & 8u) ? 2u : 0u) +
        ((u->lcr & 4u) ? (bits == 5 ? 3u : 4u) : 2u);
    unsigned divisor = (unsigned)u->dll | ((unsigned)u->dlm << 8);
    return UINT64_C(1000000000) * halves * 8u * divisor;
}

static emu_result frame_next(emu_uart *u, emu_clock *clock, bool continuous)
{
    uint64_t period = frame_period(u);
    emu_result result;
    if (!u->clock_hz || !period) return EMU_INVALID;
    if (!continuous || clock->whole != period / u->clock_hz ||
        clock->fraction != period % u->clock_hz || clock->denominator != u->clock_hz) {
        result = emu_clock_init(clock, u->now, period, u->clock_hz);
        if (result != EMU_OK) return result;
    }
    return emu_clock_next(clock);
}

static void timeout_restart(emu_uart *u)
{
    uint64_t period = frame_period(u);
    uint64_t delay;
    u->timeout = false;
    u->timeout_deadline = UINT64_MAX;
    if (!(u->fcr & 1) || !u->rx_count || !u->clock_hz || !period) return;
    delay = (period * 4u + u->clock_hz - 1u) / u->clock_hz;
    if (delay <= UINT64_MAX - u->now) u->timeout_deadline = u->now + delay;
}

static void receive(emu_uart *u, emu_uart_byte byte)
{
    if (u->rx_count >= capacity(u)) u->overrun = true;
    else {
        u->rx[(u->rx_head + u->rx_count) & 15u] = byte;
        ++u->rx_count;
    }
    timeout_restart(u);
}

static emu_result start_tx(emu_uart *u, bool continuous)
{
    emu_result result;
    if (!u->tx_count || u->tx_busy || !u->clock_hz || !frame_period(u)) return EMU_OK;
    result = frame_next(u, &u->tx_clock, continuous);
    if (result != EMU_OK) return result;
    u->tx_shift = u->tx[u->tx_head] & (uint8_t)((1u << (5u + (u->lcr & 3u))) - 1u);
    u->tx_head = (uint8_t)((u->tx_head + 1u) & 15u);
    --u->tx_count;
    u->tx_busy = true;
    u->tx_loopback = (u->mcr & 0x10u) != 0;
    if (!u->tx_count) u->thre_irq = true;
    return EMU_OK;
}

static uint8_t modem_levels(const emu_uart *u)
{
    if (!(u->mcr & 0x10u)) return u->modem;
    return (uint8_t)(((u->mcr & 2u) << 3) | ((u->mcr & 1u) << 5) |
                     ((u->mcr & 4u) << 4) | ((u->mcr & 8u) << 4));
}

static void modem_change(emu_uart *u, uint8_t before)
{
    uint8_t after = modem_levels(u);
    uint8_t changed = before ^ after;
    u->modem_delta |= (uint8_t)(((changed & 0xb0u) >> 4) |
                              (((before & 0x40u) && !(after & 0x40u)) ? 4u : 0u));
}

void emu_uart_init(emu_uart *u, uint64_t clock_hz)
{
    memset(u, 0, sizeof *u);
    u->clock_hz = clock_hz;
    u->thre_irq = true;
    u->timeout_deadline = UINT64_MAX;
}

void emu_uart_reset(emu_uart *u)
{
    uint64_t hz = u->clock_hz;
    emu_tick now = u->now;
    emu_uart_output output = u->output;
    void *context = u->output_context;
    emu_uart_init(u, hz);
    u->now = now; u->output = output; u->output_context = context;
}

static uint8_t lsr(const emu_uart *u)
{
    uint8_t status = (uint8_t)((u->rx_count ? 1u : 0u) | (u->overrun ? 2u : 0u) |
        (!u->tx_count ? 0x20u : 0u) | ((!u->tx_count && !u->tx_busy) ? 0x40u : 0u));
    unsigned i;
    if (u->rx_count) status |= u->rx[u->rx_head].errors;
    if (u->fcr & 1)
        for (i = 0; i < u->rx_count; ++i)
            if (u->rx[(u->rx_head + i) & 15u].errors) status |= 0x80u;
    return status;
}

static uint8_t iir(const emu_uart *u)
{
    uint8_t id = 1;
    if ((u->ier & 4) && (lsr(u) & 0x1e)) id = 6;
    else if ((u->ier & 1) && u->rx_count >= trigger(u)) id = 4;
    else if ((u->ier & 1) && u->timeout && u->rx_count) id = 12;
    else if ((u->ier & 2) && u->thre_irq) id = 2;
    else if ((u->ier & 8) && u->modem_delta) id = 0;
    return (uint8_t)(id | ((u->fcr & 1) ? 0xc0u : 0u));
}

bool emu_uart_irq(const emu_uart *u) { return (iir(u) & 1) == 0; }

uint8_t emu_uart_peek(const emu_uart *u, uint8_t reg)
{
    reg &= 7;
    if ((u->lcr & 0x80) && reg < 2) return reg ? u->dlm : u->dll;
    switch (reg) {
    case 0: return u->rx_count ? u->rx[u->rx_head].data : 0;
    case 1: return u->ier;
    case 2: return iir(u);
    case 3: return u->lcr;
    case 4: return u->mcr;
    case 5: return lsr(u);
    case 6: return (uint8_t)(modem_levels(u) | u->modem_delta);
    default: return u->scr;
    }
}

uint8_t emu_uart_read(emu_uart *u, uint8_t reg)
{
    uint8_t value = emu_uart_peek(u, reg);
    reg &= 7;
    if ((u->lcr & 0x80) && reg < 2) return value;
    if (reg == 0 && u->rx_count) {
        u->rx_head = (uint8_t)((u->rx_head + 1u) & 15u);
        --u->rx_count; timeout_restart(u);
    } else if (reg == 2 && (value & 15) == 2) u->thre_irq = false;
    else if (reg == 5) {
        u->overrun = false;
        if (u->rx_count) u->rx[u->rx_head].errors = 0;
    } else if (reg == 6) u->modem_delta = 0;
    return value;
}

emu_result emu_uart_write(emu_uart *u, uint8_t reg, uint8_t value)
{
    reg &= 7;
    if ((u->lcr & 0x80) && reg < 2) {
        if (reg) u->dlm = value; else u->dll = value;
        return start_tx(u, false);
    }
    switch (reg) {
    case 0:
        if (u->tx_count < capacity(u)) {
            u->tx[(u->tx_head + u->tx_count) & 15u] = value;
            ++u->tx_count; u->thre_irq = false;
            return start_tx(u, false);
        }
        ++u->dropped_tx; /* No hardware backpressure on a full FIFO. */
        return EMU_OK;
    case 1: {
        uint8_t before = u->ier;
        u->ier = value & 15;
        if (!(before & 2) && (u->ier & 2) && !u->tx_count) u->thre_irq = true;
        break;
    }
    case 2: {
        bool change = ((u->fcr ^ value) & 1) != 0;
        u->fcr = value & 0xc9;
        if (change || (value & 2)) { u->rx_head = 0; u->rx_count = 0; timeout_restart(u); }
        if (change || (value & 4)) { u->tx_head = 0; u->tx_count = 0; u->thre_irq = true; }
        break;
    }
    case 3:
        if (value & 0x40) return EMU_UNIMPLEMENTED; /* Physical BREAK waveform is not implemented. */
        u->lcr = value; return start_tx(u, false);
    case 4: {
        uint8_t before = modem_levels(u);
        u->mcr = value & 0x1f; modem_change(u, before); break;
    }
    case 7: u->scr = value; break;
    default: break;
    }
    return EMU_OK;
}

void emu_uart_modem(emu_uart *u, uint8_t levels)
{
    uint8_t before = modem_levels(u);
    u->modem = levels & 0xf0; modem_change(u, before);
}

emu_result emu_uart_queue_input(emu_uart *u, const uint8_t *bytes,
                               unsigned count, emu_tick earliest)
{
    unsigned i;
    if (count > EMU_UART_INPUT_CAPACITY - u->input_count || earliest < u->now)
        return EMU_INVALID;
    if (!u->input_count && !u->rx_busy) u->rx_earliest = earliest;
    for (i = 0; i < count; ++i) {
        unsigned slot = (u->input_head + u->input_count) % EMU_UART_INPUT_CAPACITY;
        u->input[slot] = (emu_uart_byte){ bytes[i], 0 };
        ++u->input_count;
    }
    return EMU_OK;
}

emu_result emu_uart_advance(emu_uart *u, emu_tick until)
{
    if (until < u->now) return EMU_BAD_TIME;
    for (;;) {
        emu_tick next = UINT64_MAX;
        emu_result result;
        bool can_start = !u->rx_busy && u->input_count && u->clock_hz && frame_period(u);
        emu_tick start = u->rx_earliest > u->now ? u->rx_earliest : u->now;
        if (u->tx_busy && u->tx_clock.next < next) next = u->tx_clock.next;
        if (u->rx_busy && u->rx_clock.next < next) next = u->rx_clock.next;
        if (can_start && start < next) next = start;
        if (u->timeout_deadline < next) next = u->timeout_deadline;
        if (next == UINT64_MAX || next > until) break;
        u->now = next;
        if (u->tx_busy && u->tx_clock.next == next) {
            u->tx_busy = false;
            if (u->tx_loopback) receive(u, (emu_uart_byte){u->tx_shift, 0});
            else if (u->output) u->output(u->output_context, next, u->tx_shift);
            result = start_tx(u, true);
            if (result != EMU_OK) return result;
        }
        if (u->rx_busy && u->rx_clock.next == next) {
            u->rx_busy = false;
            if (!(u->mcr & 0x10)) receive(u, u->rx_shift);
            u->rx_earliest = next;
        }
        if (can_start && start == next) {
            result = frame_next(u, &u->rx_clock,
                u->rx_clock.denominator != 0 && u->rx_clock.next == next);
            if (result != EMU_OK) return result;
            u->rx_shift = u->input[u->input_head];
            u->rx_shift.data &= (uint8_t)((1u << (5u + (u->lcr & 3u))) - 1u);
            u->input_head = (u->input_head + 1u) % EMU_UART_INPUT_CAPACITY;
            --u->input_count; u->rx_busy = true;
        }
        if (u->timeout_deadline == next) {
            u->timeout = true; u->timeout_deadline = UINT64_MAX;
        }
    }
    u->now = until;
    return EMU_OK;
}
