// SPDX-License-Identifier: Apache-2.0
#include "sensors.h"

// ---- SHT4x: commands, answers of two 16-bit words each followed by a CRC-8 (polynomial 0x31, start 0xFF)
static uint8_t crc8(const uint8_t *d, size_t n) {
    uint8_t c = 0xFF;
    while (n--) {
        c ^= *d++;
        for (int i = 0; i < 8; i++) c = c & 0x80 ? (uint8_t)(c << 1 ^ 0x31) : (uint8_t)(c << 1);
    }
    return c;
}

bool sht4x_probe(const iot_i2c_t *b) {
    uint8_t cmd = 0x89, d[6];                       // serial number
    if (!b->write(b->ctx, 0x44, &cmd, 1, false)) return false;
    b->delay_ms(1);
    return b->read(b->ctx, 0x44, d, 6) && crc8(d, 2) == d[2] && crc8(d + 3, 2) == d[5];
}

bool sht4x_read(const iot_i2c_t *b, float *t, float *rh) {
    uint8_t cmd = 0xFD, d[6];                       // high repeatability, under 10 ms
    if (!b->write(b->ctx, 0x44, &cmd, 1, false)) return false;
    b->delay_ms(10);
    if (!b->read(b->ctx, 0x44, d, 6) || crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) return false;
    *t = -45.0f + 175.0f * (float)(d[0] << 8 | d[1]) / 65535.0f;
    float h = -6.0f + 125.0f * (float)(d[3] << 8 | d[4]) / 65535.0f;
    *rh = h < 0 ? 0 : h > 100 ? 100 : h;
    return true;
}

// ---- BME280 / BMP280: calibration words read once, one forced measurement per reading, Bosch's compensation
static bool bme280_at(const iot_i2c_t *b, uint8_t addr, bme280_t *d) {
    uint8_t id, c[26], h[7];
    if (!iot_i2c_reg_read(b, addr, 0xD0, &id, 1) || (id != 0x60 && id != 0x58)) return false;
    if (!iot_i2c_reg_read(b, addr, 0x88, c, sizeof c)) return false;
    d->t1 = (uint16_t)(c[0] | c[1] << 8);
    d->t2 = (int16_t)(c[2] | c[3] << 8);
    d->t3 = (int16_t)(c[4] | c[5] << 8);
    d->p1 = (uint16_t)(c[6] | c[7] << 8);
    int16_t *p = &d->p2;
    for (int i = 0; i < 8; i++) p[i] = (int16_t)(c[8 + 2 * i] | c[9 + 2 * i] << 8);
    d->h1 = c[25];
    if (id == 0x60) {
        if (!iot_i2c_reg_read(b, addr, 0xE1, h, sizeof h)) return false;
        d->h2 = (int16_t)(h[0] | h[1] << 8);
        d->h3 = h[2];
        d->h4 = (int16_t)((int8_t)h[3] * 16 | (h[4] & 0x0F));
        d->h5 = (int16_t)((int8_t)h[5] * 16 | h[4] >> 4);
        d->h6 = (int8_t)h[6];
    }
    d->addr = addr;
    d->id = id;
    return true;
}

bool bme280_probe(const iot_i2c_t *b, bme280_t *d) {
    return bme280_at(b, 0x76, d) || bme280_at(b, 0x77, d);
}

bool bme280_read(const iot_i2c_t *b, const bme280_t *d, float *t, float *hpa, float *rh) {
    uint8_t hum[2] = {0xF2, 0x01}, meas[2] = {0xF4, 0x25}, r[8];  // 1x oversampling, forced mode
    if (d->id == 0x60 && !b->write(b->ctx, d->addr, hum, 2, false)) return false;
    if (!b->write(b->ctx, d->addr, meas, 2, false)) return false;
    b->delay_ms(10);
    if (!iot_i2c_reg_read(b, d->addr, 0xF7, r, d->id == 0x60 ? 8 : 6)) return false;
    int32_t ap = r[0] << 12 | r[1] << 4 | r[2] >> 4, at = r[3] << 12 | r[4] << 4 | r[5] >> 4;
    if (at == 0x80000) return false;
    double v1 = (at / 16384.0 - d->t1 / 1024.0) * d->t2;
    double v2 = (at / 131072.0 - d->t1 / 8192.0) * (at / 131072.0 - d->t1 / 8192.0) * d->t3;
    double fine = v1 + v2;
    *t = (float)(fine / 5120.0);
    v1 = fine / 2.0 - 64000.0;
    v2 = v1 * v1 * d->p6 / 32768.0 + v1 * d->p5 * 2.0;
    v2 = v2 / 4.0 + d->p4 * 65536.0;
    v1 = (d->p3 * v1 * v1 / 524288.0 + d->p2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * d->p1;
    if (v1 == 0) return false;
    double pa = 1048576.0 - ap;
    pa = (pa - v2 / 4096.0) * 6250.0 / v1;
    pa += (d->p9 * pa * pa / 2147483648.0 + pa * d->p8 / 32768.0 + d->p7) / 16.0;
    *hpa = (float)(pa / 100.0);
    if (d->id == 0x60 && rh) {
        int32_t ah = r[6] << 8 | r[7];
        double h = fine - 76800.0;
        h = (ah - (d->h4 * 64.0 + d->h5 / 16384.0 * h)) *
            (d->h2 / 65536.0 * (1.0 + d->h6 / 67108864.0 * h * (1.0 + d->h3 / 67108864.0 * h)));
        h *= 1.0 - d->h1 * h / 524288.0;
        *rh = (float)(h < 0 ? 0 : h > 100 ? 100 : h);
    }
    return true;
}

// ---- BH1750: power on, continuous 1 lx resolution, two bytes big endian / 1.2
static bool bh1750_at(const iot_i2c_t *b, uint8_t addr) {
    uint8_t on = 0x01, cont = 0x10;
    return b->write(b->ctx, addr, &on, 1, false) && b->write(b->ctx, addr, &cont, 1, false);
}

bool bh1750_probe(const iot_i2c_t *b, uint8_t *addr) {
    if (bh1750_at(b, 0x23)) { *addr = 0x23; return true; }
    if (bh1750_at(b, 0x5C)) { *addr = 0x5C; return true; }
    return false;
}

bool bh1750_read(const iot_i2c_t *b, uint8_t addr, float *lux) {
    uint8_t d[2];
    if (!b->read(b->ctx, addr, d, 2)) return false;
    *lux = (float)(d[0] << 8 | d[1]) / 1.2f;
    return true;
}

// ---- VEML6040: 40 ms integration, continuous; lux from the green channel
bool veml6040_probe(const iot_i2c_t *b) {
    uint8_t conf[3] = {0x00, 0x00, 0x00};
    return iot_i2c_present(b, 0x10) && b->write(b->ctx, 0x10, conf, 3, false);
}

bool veml6040_read(const iot_i2c_t *b, unsigned rgbw[4], float *lux) {
    for (int i = 0; i < 4; i++) {
        uint8_t d[2];
        if (!iot_i2c_reg_read(b, 0x10, (uint8_t)(0x08 + i), d, 2)) return false;
        rgbw[i] = (unsigned)(d[0] | d[1] << 8);
    }
    *lux = (float)rgbw[1] * 0.25168f;
    return true;
}
