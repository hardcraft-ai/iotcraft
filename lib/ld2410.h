// SPDX-License-Identifier: Apache-2.0
// Reports of a 24 GHz presence radar of the LD2410 family, fed byte by byte from its serial port (256000 bit/s).
// It reports about ten times a second, unasked, in frames:
//   F4 F3 F2 F1, length (2 bytes, little endian), payload, F8 F7 F6 F5
// A basic report's payload: 02 AA, state, moving distance (2), moving energy, still distance (2), still energy,
// detection distance (2), 55 00. Engineering reports (01 AA ...) start with the same fields.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t state;          // 0 nobody, 1 moving, 2 still, 3 moving and still
    uint16_t move_cm, still_cm, detect_cm;
    uint8_t move_energy, still_energy;
    uint32_t frames, bad;
    uint32_t last_ms;       // when the last good report came
    // parser
    uint8_t buf[64];
    unsigned pos, len;
} ld2410_t;

// Feed one byte; true when it completed a report
bool ld2410_byte(ld2410_t *r, uint8_t c, uint32_t now_ms);
const char *ld2410_state_name(uint8_t state);
