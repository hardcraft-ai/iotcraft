// SPDX-License-Identifier: Apache-2.0
// 24 GHz presence radar of the LD2410 family on UART1 (256000 bit/s), in its default reporting mode.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool seen;              // a report arrived in the last 2 s
    uint8_t state;          // 0 nobody, 1 moving, 2 still, 3 moving and still
    uint16_t move_cm, still_cm, detect_cm;
    uint8_t move_energy, still_energy;  // 0-100
    bool out;               // the radar's presence output pin
    uint32_t frames, bad;   // reports parsed, reports thrown away
} radar_t;

void radar_init(void);
void radar_poll(void);
const radar_t *radar(void);
const char *radar_state_name(uint8_t state);
