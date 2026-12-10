// SPDX-License-Identifier: Apache-2.0
// The radar reports about ten times a second, unasked, in frames:
//   F4 F3 F2 F1, length (2 bytes, little endian), payload, F8 F7 F6 F5
// A basic report's payload: 02 AA, state, moving distance (2), moving energy, still distance (2), still energy,
// detection distance (2), 55 00. Engineering reports (01 AA ...) carry the same fields first and are read the same way.
#include "radar.h"

#include <string.h>

#include "hardware/uart.h"
#include "pico/stdlib.h"
#include "pins.h"

#define UART uart1

static radar_t r;
static uint8_t buf[64];
static unsigned pos, len;
static uint32_t last_ms;
static const uint8_t head[4] = {0xF4, 0xF3, 0xF2, 0xF1}, tail[4] = {0xF8, 0xF7, 0xF6, 0xF5};

void radar_init(void) {
    uart_init(UART, 256000);
    gpio_set_function(PIN_RADAR_TX, GPIO_FUNC_UART);
    gpio_set_function(PIN_RADAR_RX, GPIO_FUNC_UART);
    gpio_init(PIN_RADAR_OUT);
    gpio_set_dir(PIN_RADAR_OUT, GPIO_IN);
    gpio_pull_down(PIN_RADAR_OUT);
}

static void report(const uint8_t *p, unsigned n) {
    if (n < 13 || (p[0] != 0x01 && p[0] != 0x02) || p[1] != 0xAA) { r.bad++; return; }
    r.state = p[2] & 3;
    r.move_cm = (uint16_t)(p[3] | p[4] << 8);
    r.move_energy = p[5];
    r.still_cm = (uint16_t)(p[6] | p[7] << 8);
    r.still_energy = p[8];
    r.detect_cm = (uint16_t)(p[9] | p[10] << 8);
    r.frames++;
    last_ms = to_ms_since_boot(get_absolute_time());
}

static void byte(uint8_t c) {
    if (pos < 4) {                              // header
        if (c == head[pos]) pos++;
        else pos = c == head[0];
        return;
    }
    buf[pos - 4] = c;
    pos++;
    if (pos == 6) {
        len = (unsigned)(buf[0] | buf[1] << 8);
        if (len + 6 > sizeof buf) { r.bad++; pos = 0; }
        return;
    }
    if (pos < 6 || pos < 4 + 2 + len + 4) return;
    if (!memcmp(buf + 2 + len, tail, 4)) report(buf + 2, len);
    else r.bad++;
    pos = 0;
}

void radar_poll(void) {
    while (uart_is_readable(UART)) byte((uint8_t)uart_getc(UART));
    r.out = gpio_get(PIN_RADAR_OUT);
    r.seen = r.frames && to_ms_since_boot(get_absolute_time()) - last_ms < 2000;
}

const radar_t *radar(void) { return &r; }

const char *radar_state_name(uint8_t state) {
    static const char *const names[] = {"none", "moving", "still", "moving+still"};
    return names[state & 3];
}
