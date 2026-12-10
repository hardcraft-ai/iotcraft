// SPDX-License-Identifier: Apache-2.0
// Sensors on the I2C bus, found by probing their addresses at start and on ++scan.
#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    bool has_t, has_rh, has_p, has_lux, has_rgbw;
    float t;            // °C, from the humidity sensor if there is one, else the pressure sensor
    float rh;           // % relative humidity
    float p;            // hPa
    float lux;
    unsigned rgbw[4];   // raw counts of the colour sensor
    float t2;           // °C from the pressure sensor when the humidity sensor gives t
    bool has_t2;
    unsigned errors;    // failed reads since start
} sensors_t;

void sensors_init(void);
// Probe the bus again; writes a line per sensor found into b.
void sensors_scan(char *b, size_t size);
// Measure every sensor found. Blocks about 20 ms.
void sensors_read(sensors_t *s);
// The CPU's own temperature, °C.
float sensors_cpu_temp(void);
