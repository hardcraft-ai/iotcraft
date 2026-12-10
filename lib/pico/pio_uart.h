// SPDX-License-Identifier: Apache-2.0
// A serial port on any two pins through PIO, for a device whose pins are not on a hardware UART.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    unsigned rx, tx;            // pins; tx may be ~0u for receive only
    unsigned baud;
    // filled by pio_uart_init
    void *pio;
    unsigned sm_rx, sm_tx;
} pio_uart_t;

bool pio_uart_init(pio_uart_t *u);
bool pio_uart_get(pio_uart_t *u, uint8_t *c);
void pio_uart_put(pio_uart_t *u, uint8_t c);
