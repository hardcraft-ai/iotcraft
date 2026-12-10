// SPDX-License-Identifier: Apache-2.0
// Pins of the room sensor on a Raspberry Pi Pico W. See docs/room-sensor.md for the wiring.
#pragma once

#define PIN_SDA         4   // I2C0, Qwiic / Grove sensors, 3.3 V
#define PIN_SCL         5
#define PIN_RADAR_TX    8   // UART1 out, to the presence radar's RX
#define PIN_RADAR_RX    9   // UART1 in, from the presence radar's TX
#define PIN_RADAR_OUT   10  // the radar's presence output, high = someone there
#define PIN_IR_TX       16  // carrier PWM to the infrared LED driver
#define PIN_IR_RX       17  // demodulating infrared receiver, low while a burst is received
#define PIN_PIR         18  // optional passive infrared detector, high = motion
