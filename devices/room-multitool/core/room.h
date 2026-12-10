// SPDX-License-Identifier: Apache-2.0
// The room multitool's face to the world, the same in every build: the readings, their JSON line, and the commands
// on the Hardcraft line protocol (craftcore). A build measures; this part speaks. See ../README.md.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool has_t, has_rh, has_p, has_t2, has_lux, has_rgbw, has_presence, has_pir, has_db;
    float t, rh, p, t2, lux, db;
    unsigned rgbw[4];
    const char *presence;           // "none", "moving", "still", "moving+still"
    unsigned move_cm, move_e, still_cm, still_e;
    bool pir;
    float cpu_t;
    unsigned errors;
} room_readings_t;

typedef struct {
    // Measure everything the build has; may block some tens of milliseconds.
    void (*sample)(room_readings_t *r);
    // ++scan: what the build found, a line per sensor
    void (*scan)(char *b, size_t size);
    // ++radar: the radar's state and counters in a line; NULL if the build has none
    void (*radar)(char *b, size_t size);
    // ++ir ...: false if the build has no infrared or does not know the subcommand
    bool (*ir)(const char *args);
    const char *ir_help;
} room_build_t;

void room_init(const room_build_t *build);
// Commands for craftcore's device handler: true if it was one of the room's
bool room_command(const char *line);
// From the main loop, with the time in milliseconds since start
void room_poll(uint32_t ms);
extern const char room_help[];
