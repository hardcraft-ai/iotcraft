// SPDX-License-Identifier: Apache-2.0
#include "pio_uart.h"

#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "pio_uart.pio.h"

bool pio_uart_init(pio_uart_t *u) {
    PIO pio = pio0;
    float div = (float)clock_get_hz(clk_sys) / (8.0f * (float)u->baud);
    if (!pio_can_add_program(pio, &pio_uart_rx_program)) pio = pio1;
    int sm = pio_claim_unused_sm(pio, false);
    if (sm < 0 || !pio_can_add_program(pio, &pio_uart_rx_program)) return false;
    unsigned off = pio_add_program(pio, &pio_uart_rx_program);
    pio_sm_set_consecutive_pindirs(pio, (unsigned)sm, u->rx, 1, false);
    pio_gpio_init(pio, u->rx);
    gpio_pull_up(u->rx);
    pio_sm_config c = pio_uart_rx_program_get_default_config(off);
    sm_config_set_in_pins(&c, u->rx);
    sm_config_set_jmp_pin(&c, u->rx);
    sm_config_set_in_shift(&c, true, false, 32);    // right: the first bit ends up lowest of the top byte
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    sm_config_set_clkdiv(&c, div);
    pio_sm_init(pio, (unsigned)sm, off, &c);
    pio_sm_set_enabled(pio, (unsigned)sm, true);
    u->pio = pio;
    u->sm_rx = (unsigned)sm;
    u->sm_tx = ~0u;
    if (u->tx == ~0u) return true;

    sm = pio_claim_unused_sm(pio, false);
    if (sm < 0 || !pio_can_add_program(pio, &pio_uart_tx_program)) return false;
    off = pio_add_program(pio, &pio_uart_tx_program);
    pio_sm_set_pins_with_mask(pio, (unsigned)sm, 1u << u->tx, 1u << u->tx);
    pio_sm_set_pindirs_with_mask(pio, (unsigned)sm, 1u << u->tx, 1u << u->tx);
    pio_gpio_init(pio, u->tx);
    c = pio_uart_tx_program_get_default_config(off);
    sm_config_set_out_shift(&c, true, false, 32);
    sm_config_set_out_pins(&c, u->tx, 1);
    sm_config_set_sideset_pins(&c, u->tx);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&c, div);
    pio_sm_init(pio, (unsigned)sm, off, &c);
    pio_sm_set_enabled(pio, (unsigned)sm, true);
    u->sm_tx = (unsigned)sm;
    return true;
}

bool pio_uart_get(pio_uart_t *u, uint8_t *c) {
    PIO pio = u->pio;
    if (pio_sm_is_rx_fifo_empty(pio, u->sm_rx)) return false;
    *c = (uint8_t)(pio_sm_get(pio, u->sm_rx) >> 24);
    return true;
}

void pio_uart_put(pio_uart_t *u, uint8_t c) {
    if (u->sm_tx == ~0u) return;
    pio_sm_put_blocking(u->pio, u->sm_tx, c);
}
