#ifndef JRE8EMU_UART_H
#define JRE8EMU_UART_H

#include "scheduler.h"
#define EMU_UART_INPUT_CAPACITY 4096
typedef void (*emu_uart_output)(void *context, emu_tick tick, uint8_t data);
typedef struct { uint8_t data, errors; } emu_uart_byte;
typedef struct {
    emu_tick now, rx_earliest, timeout_deadline;
    uint64_t clock_hz;
    uint64_t dropped_tx;
    uint8_t dll, dlm, ier, lcr, mcr, fcr, scr, modem, modem_delta;
    uint8_t rx_head, rx_count, tx_head, tx_count;
    emu_uart_byte rx[16], rx_shift, input[EMU_UART_INPUT_CAPACITY];
    uint8_t tx[16], tx_shift;
    unsigned input_head, input_count;
    bool tx_busy, rx_busy, thre_irq, overrun, timeout, tx_loopback;
    emu_clock tx_clock, rx_clock;
    emu_uart_output output;
    void *output_context;
} emu_uart;

void emu_uart_init(emu_uart *uart, uint64_t clock_hz);
void emu_uart_reset(emu_uart *uart);
emu_result emu_uart_advance(emu_uart *uart, emu_tick until);
emu_result emu_uart_write(emu_uart *uart, uint8_t reg, uint8_t value);
uint8_t emu_uart_read(emu_uart *uart, uint8_t reg);
uint8_t emu_uart_peek(const emu_uart *uart, uint8_t reg);
bool emu_uart_irq(const emu_uart *uart);
void emu_uart_modem(emu_uart *uart, uint8_t levels);
/* Host wire queue is separate from the real 1/16-byte receiver FIFO. Data
 * reaches RBR only after framed character deadlines; errors use LSR bits 2-4. */
emu_result emu_uart_queue_input(emu_uart *uart, const uint8_t *bytes,
                               unsigned count, emu_tick earliest);

#endif
