// SPDX-License-Identifier: Apache-2.0
// Drivers of the I2C sensors IoTCraft uses. Each takes a bus and answers false when the sensor does not.
//   SHT4x     0x44           temperature, humidity
//   BME280    0x76 / 0x77    pressure, temperature, humidity (BMP280: no humidity)
//   BH1750    0x23 / 0x5C    light
//   VEML6040  0x10           light in red, green, blue and white
#pragma once
#include "i2c.h"

bool sht4x_probe(const iot_i2c_t *b);
bool sht4x_read(const iot_i2c_t *b, float *t, float *rh);

typedef struct {
    uint8_t addr, id;               // id 0x60 BME280, 0x58 BMP280
    uint16_t t1, p1;
    int16_t t2, t3, p2, p3, p4, p5, p6, p7, p8, p9;
    uint8_t h1, h3;
    int16_t h2, h4, h5;
    int8_t h6;
} bme280_t;
bool bme280_probe(const iot_i2c_t *b, bme280_t *d);
// rh is left alone on a BMP280
bool bme280_read(const iot_i2c_t *b, const bme280_t *d, float *t, float *hpa, float *rh);

bool bh1750_probe(const iot_i2c_t *b, uint8_t *addr);
bool bh1750_read(const iot_i2c_t *b, uint8_t addr, float *lux);

bool veml6040_probe(const iot_i2c_t *b);
bool veml6040_read(const iot_i2c_t *b, unsigned rgbw[4], float *lux);
