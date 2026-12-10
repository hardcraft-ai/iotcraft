// SPDX-License-Identifier: Apache-2.0
// A software I2C bus on any two GPIO pins of a Raspberry Pi Pico, about 100 kHz. The lines are driven low or let go
// (open drain), with the pins' own pull-ups beside the module's. Lets every sensor have its own pair of pins.
#pragma once
#include "i2c.h"

typedef struct {
    unsigned sda, scl;
} softi2c_t;

// Fills bus so that the drivers can use it; frees a bus a sensor holds low.
void softi2c_init(softi2c_t *s, iot_i2c_t *bus);
