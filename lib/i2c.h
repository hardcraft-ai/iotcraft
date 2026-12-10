// SPDX-License-Identifier: Apache-2.0
// The I2C bus as the sensor drivers see it: two calls and a delay, so that a driver runs on any processor and on a
// hardware or a software bus alike. A build fills one iot_i2c_t per bus.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct iot_i2c {
    void *ctx;
    // Write n bytes to the 7-bit address; nostop leaves the bus held for a read that follows. True if all were taken.
    bool (*write)(void *ctx, uint8_t addr, const uint8_t *data, size_t n, bool nostop);
    bool (*read)(void *ctx, uint8_t addr, uint8_t *data, size_t n);
    void (*delay_ms)(unsigned ms);
} iot_i2c_t;

static inline bool iot_i2c_present(const iot_i2c_t *b, uint8_t addr) {
    uint8_t x;
    return b->read(b->ctx, addr, &x, 1);
}

static inline bool iot_i2c_reg_read(const iot_i2c_t *b, uint8_t addr, uint8_t reg, uint8_t *d, size_t n) {
    return b->write(b->ctx, addr, &reg, 1, true) && b->read(b->ctx, addr, d, n);
}
