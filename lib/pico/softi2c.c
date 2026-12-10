// SPDX-License-Identifier: Apache-2.0
#include "softi2c.h"

#include "pico/stdlib.h"

#define HALF_US 5
#define STRETCH_US 1000

static void let_go(unsigned pin) { gpio_set_dir(pin, GPIO_IN); }
static void pull(unsigned pin) { gpio_set_dir(pin, GPIO_OUT); }
static void half(void) { busy_wait_us_32(HALF_US); }

static bool scl_up(const softi2c_t *s) {
    let_go(s->scl);
    uint32_t t = time_us_32();
    while (!gpio_get(s->scl))                       // a sensor may hold the clock while it works
        if (time_us_32() - t > STRETCH_US) return false;
    return true;
}

static void start(const softi2c_t *s) {
    let_go(s->sda);
    scl_up(s);
    half();
    pull(s->sda);
    half();
    pull(s->scl);
}

static void stop(const softi2c_t *s) {
    pull(s->sda);
    half();
    scl_up(s);
    half();
    let_go(s->sda);
    half();
}

static bool put(const softi2c_t *s, uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        if (b >> i & 1) let_go(s->sda); else pull(s->sda);
        half();
        if (!scl_up(s)) return false;
        half();
        pull(s->scl);
    }
    let_go(s->sda);
    half();
    if (!scl_up(s)) return false;
    bool ack = !gpio_get(s->sda);
    half();
    pull(s->scl);
    return ack;
}

static uint8_t get(const softi2c_t *s, bool ack) {
    uint8_t b = 0;
    let_go(s->sda);
    for (int i = 0; i < 8; i++) {
        half();
        scl_up(s);
        b = (uint8_t)(b << 1 | gpio_get(s->sda));
        half();
        pull(s->scl);
    }
    if (ack) pull(s->sda);
    half();
    scl_up(s);
    half();
    pull(s->scl);
    let_go(s->sda);
    return b;
}

static bool wr(void *ctx, uint8_t addr, const uint8_t *d, size_t n, bool nostop) {
    const softi2c_t *s = ctx;
    start(s);
    bool ok = put(s, (uint8_t)(addr << 1));
    for (size_t i = 0; ok && i < n; i++) ok = put(s, d[i]);
    if (!ok || !nostop) stop(s);
    return ok;
}

static bool rd(void *ctx, uint8_t addr, uint8_t *d, size_t n) {
    const softi2c_t *s = ctx;
    start(s);
    bool ok = put(s, (uint8_t)(addr << 1 | 1));
    for (size_t i = 0; ok && i < n; i++) d[i] = get(s, i + 1 < n);
    stop(s);
    return ok;
}

static void delay(unsigned ms) { sleep_ms(ms); }

void softi2c_init(softi2c_t *s, iot_i2c_t *bus) {
    unsigned pins[2] = {s->sda, s->scl};
    for (int i = 0; i < 2; i++) {
        gpio_init(pins[i]);
        gpio_pull_up(pins[i]);
        gpio_put(pins[i], 0);
        let_go(pins[i]);
    }
    // A sensor reset in the middle of a read may hold SDA low: clock it out
    for (int i = 0; i < 9 && !gpio_get(s->sda); i++) {
        pull(s->scl);
        half();
        let_go(s->scl);
        half();
    }
    stop(s);
    bus->ctx = s;
    bus->write = wr;
    bus->read = rd;
    bus->delay_ms = delay;
}
