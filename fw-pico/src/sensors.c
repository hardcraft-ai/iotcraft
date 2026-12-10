// SPDX-License-Identifier: Apache-2.0
// I2C sensors of the room sensor. Each one is optional: the bus is probed and whatever answers is used.
//   SHT40 (0x44)            temperature and humidity, the reference for both
//   BME280 / BMP280 (0x76, 0x77)  pressure, and humidity on a BME280 when there is no SHT40
//   VEML6040 (0x10)         red, green, blue and white light; lux from green
//   BH1750 (0x23)           lux
#include "sensors.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hardware/adc.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"
#include "pins.h"

#define BUS i2c0
#define TIMEOUT_US 5000

static bool sht40, veml6040, bh1750;
static uint8_t bme_addr, bme_id;        // bme_id 0x60 BME280, 0x58 BMP280

static struct {
    uint16_t t1, p1;
    int16_t t2, t3, p2, p3, p4, p5, p6, p7, p8, p9;
    uint8_t h1, h3;
    int16_t h2, h4, h5;
    int8_t h6;
} cal;

static bool wr(uint8_t addr, const uint8_t *d, size_t n, bool nostop) {
    return i2c_write_timeout_us(BUS, addr, d, n, nostop, TIMEOUT_US) == (int)n;
}

static bool rd(uint8_t addr, uint8_t *d, size_t n) {
    return i2c_read_timeout_us(BUS, addr, d, n, false, TIMEOUT_US) == (int)n;
}

static bool reg_rd(uint8_t addr, uint8_t reg, uint8_t *d, size_t n) {
    return wr(addr, &reg, 1, true) && rd(addr, d, n);
}

static bool present(uint8_t addr) {
    uint8_t b;
    return rd(addr, &b, 1);
}

// Sensirion CRC-8: polynomial 0x31, start 0xFF
static uint8_t crc8(const uint8_t *d, size_t n) {
    uint8_t c = 0xFF;
    while (n--) {
        c ^= *d++;
        for (int i = 0; i < 8; i++) c = c & 0x80 ? (uint8_t)(c << 1 ^ 0x31) : (uint8_t)(c << 1);
    }
    return c;
}

static bool bme_setup(uint8_t addr) {
    uint8_t id, c[26], h[7];
    if (!reg_rd(addr, 0xD0, &id, 1) || (id != 0x60 && id != 0x58)) return false;
    if (!reg_rd(addr, 0x88, c, sizeof c)) return false;
    cal.t1 = (uint16_t)(c[0] | c[1] << 8);
    cal.t2 = (int16_t)(c[2] | c[3] << 8);
    cal.t3 = (int16_t)(c[4] | c[5] << 8);
    cal.p1 = (uint16_t)(c[6] | c[7] << 8);
    int16_t *p = &cal.p2;
    for (int i = 0; i < 8; i++) p[i] = (int16_t)(c[8 + 2 * i] | c[9 + 2 * i] << 8);
    cal.h1 = c[25];
    if (id == 0x60) {
        if (!reg_rd(addr, 0xE1, h, sizeof h)) return false;
        cal.h2 = (int16_t)(h[0] | h[1] << 8);
        cal.h3 = h[2];
        cal.h4 = (int16_t)((int8_t)h[3] * 16 | (h[4] & 0x0F));
        cal.h5 = (int16_t)((int8_t)h[5] * 16 | h[4] >> 4);
        cal.h6 = (int8_t)h[6];
    }
    bme_addr = addr;
    bme_id = id;
    return true;
}

static void probe(void) {
    uint8_t cmd = 0x89, b[6];       // SHT4x serial number
    sht40 = wr(0x44, &cmd, 1, false) && (sleep_ms(1), rd(0x44, b, 6)) && crc8(b, 2) == b[2];
    bme_addr = 0;
    if (!bme_setup(0x76)) bme_setup(0x77);
    veml6040 = present(0x10);
    if (veml6040) {
        uint8_t conf[3] = {0x00, 0x00, 0x00};   // 40 ms integration, continuous
        veml6040 = wr(0x10, conf, 3, false);
    }
    bh1750 = present(0x23);
    if (bh1750) {
        uint8_t on = 0x01, cont = 0x10;         // power on, continuous 1 lx resolution
        bh1750 = wr(0x23, &on, 1, false) && wr(0x23, &cont, 1, false);
    }
}

void sensors_init(void) {
    i2c_init(BUS, 100 * 1000);
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA);
    gpio_pull_up(PIN_SCL);
    adc_init();
    adc_set_temp_sensor_enabled(true);
    probe();
}

void sensors_scan(char *b, size_t size) {
    probe();
    int n = 0;
    b[0] = 0;
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (!present(a)) continue;
        const char *what = a == 0x44 && sht40 ? "SHT40 temperature, humidity"
                         : a == bme_addr ? (bme_id == 0x60 ? "BME280 pressure, temperature, humidity" : "BMP280 pressure, temperature")
                         : a == 0x10 && veml6040 ? "VEML6040 light, colour"
                         : a == 0x23 && bh1750 ? "BH1750 light"
                         : "unknown";
        n += snprintf(b + n, size - (size_t)n, "0x%02X %s\n", a, what);
        if ((size_t)n >= size - 1) break;
    }
    if (!n) snprintf(b, size, "no I2C devices (SDA GP%d, SCL GP%d)\n", PIN_SDA, PIN_SCL);
}

static bool sht40_read(float *t, float *rh) {
    uint8_t cmd = 0xFD, d[6];       // high repeatability, at most 9 ms
    if (!wr(0x44, &cmd, 1, false)) return false;
    sleep_ms(10);
    if (!rd(0x44, d, 6) || crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) return false;
    *t = -45.0f + 175.0f * (float)(d[0] << 8 | d[1]) / 65535.0f;
    float h = -6.0f + 125.0f * (float)(d[3] << 8 | d[4]) / 65535.0f;
    *rh = h < 0 ? 0 : h > 100 ? 100 : h;
    return true;
}

// One forced measurement with 1x oversampling; Bosch's compensation in floating point
static bool bme_read(float *t, float *p, float *rh) {
    uint8_t hum[2] = {0xF2, 0x01}, meas[2] = {0xF4, 0x25}, d[8];
    if (bme_id == 0x60 && !wr(bme_addr, hum, 2, false)) return false;
    if (!wr(bme_addr, meas, 2, false)) return false;
    sleep_ms(10);
    if (!reg_rd(bme_addr, 0xF7, d, bme_id == 0x60 ? 8 : 6)) return false;
    int32_t ap = d[0] << 12 | d[1] << 4 | d[2] >> 4, at = d[3] << 12 | d[4] << 4 | d[5] >> 4;
    if (at == 0x80000) return false;        // measurement skipped
    double v1 = (at / 16384.0 - cal.t1 / 1024.0) * cal.t2;
    double v2 = (at / 131072.0 - cal.t1 / 8192.0) * (at / 131072.0 - cal.t1 / 8192.0) * cal.t3;
    double fine = v1 + v2;
    *t = (float)(fine / 5120.0);

    v1 = fine / 2.0 - 64000.0;
    v2 = v1 * v1 * cal.p6 / 32768.0 + v1 * cal.p5 * 2.0;
    v2 = v2 / 4.0 + cal.p4 * 65536.0;
    v1 = (cal.p3 * v1 * v1 / 524288.0 + cal.p2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * cal.p1;
    if (v1 == 0) return false;
    double pa = 1048576.0 - ap;
    pa = (pa - v2 / 4096.0) * 6250.0 / v1;
    pa += (cal.p9 * pa * pa / 2147483648.0 + pa * cal.p8 / 32768.0 + cal.p7) / 16.0;
    *p = (float)(pa / 100.0);

    if (bme_id == 0x60 && rh) {
        int32_t ah = d[6] << 8 | d[7];
        double h = fine - 76800.0;
        h = (ah - (cal.h4 * 64.0 + cal.h5 / 16384.0 * h)) *
            (cal.h2 / 65536.0 * (1.0 + cal.h6 / 67108864.0 * h * (1.0 + cal.h3 / 67108864.0 * h)));
        h *= 1.0 - cal.h1 * h / 524288.0;
        *rh = (float)(h < 0 ? 0 : h > 100 ? 100 : h);
    }
    return true;
}

static bool veml_read(unsigned rgbw[4]) {
    for (int i = 0; i < 4; i++) {
        uint8_t d[2];
        if (!reg_rd(0x10, (uint8_t)(0x08 + i), d, 2)) return false;
        rgbw[i] = (unsigned)(d[0] | d[1] << 8);
    }
    return true;
}

void sensors_read(sensors_t *s) {
    unsigned errors = s->errors;
    memset(s, 0, sizeof *s);
    s->errors = errors;
    if (sht40) {
        if (sht40_read(&s->t, &s->rh)) s->has_t = s->has_rh = true;
        else s->errors++;
    }
    if (bme_addr) {
        float t, p, rh;
        if (bme_read(&t, &p, bme_id == 0x60 && !s->has_rh ? &rh : NULL)) {
            s->p = p;
            s->has_p = true;
            if (s->has_t) { s->t2 = t; s->has_t2 = true; }
            else { s->t = t; s->has_t = true; }
            if (bme_id == 0x60 && !s->has_rh) { s->rh = rh; s->has_rh = true; }
        } else {
            s->errors++;
        }
    }
    if (veml6040) {
        if (veml_read(s->rgbw)) {
            s->has_rgbw = s->has_lux = true;
            s->lux = (float)s->rgbw[1] * 0.25168f;   // green channel at 40 ms integration
        } else {
            s->errors++;
        }
    } else if (bh1750) {
        uint8_t d[2];
        if (rd(0x23, d, 2)) { s->lux = (float)(d[0] << 8 | d[1]) / 1.2f; s->has_lux = true; }
        else s->errors++;
    }
}

float sensors_cpu_temp(void) {
    adc_select_input(4);
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += adc_read();
    float v = (float)sum / 16.0f * 3.3f / 4096.0f;
    return 27.0f - (v - 0.706f) / 0.001721f;
}
