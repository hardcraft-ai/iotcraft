// SPDX-License-Identifier: Apache-2.0
// Infrared remote: learn a remote's signal as raw timings into a slot, send a slot again. Heat pumps send their whole
// state (mode, temperature, fan) in every press, so a slot per state that is wanted is enough to drive one; a server
// that knows the format can also write a slot with ++ir add.
#pragma once
#include <stdbool.h>

#define IR_SLOTS 8
#define IR_MAX 700          // durations in a slot: mark, space, mark, ... in microseconds

void ir_init(void);
void ir_poll(void);
// ++ir <subcommand>: handles it and replies; false if it is not one
bool ir_command(const char *args);
extern const char ir_help[];
