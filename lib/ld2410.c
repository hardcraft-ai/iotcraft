// SPDX-License-Identifier: Apache-2.0
#include "ld2410.h"

#include <string.h>

static const uint8_t head[4] = {0xF4, 0xF3, 0xF2, 0xF1}, tail[4] = {0xF8, 0xF7, 0xF6, 0xF5};

static bool report(ld2410_t *r, const uint8_t *p, unsigned n, uint32_t now) {
    if (n < 13 || (p[0] != 0x01 && p[0] != 0x02) || p[1] != 0xAA) { r->bad++; return false; }
    r->state = p[2] & 3;
    r->move_cm = (uint16_t)(p[3] | p[4] << 8);
    r->move_energy = p[5];
    r->still_cm = (uint16_t)(p[6] | p[7] << 8);
    r->still_energy = p[8];
    r->detect_cm = (uint16_t)(p[9] | p[10] << 8);
    r->frames++;
    r->last_ms = now;
    return true;
}

bool ld2410_byte(ld2410_t *r, uint8_t c, uint32_t now) {
    if (r->pos < 4) {
        if (c == head[r->pos]) r->pos++;
        else r->pos = c == head[0];
        return false;
    }
    r->buf[r->pos - 4] = c;
    r->pos++;
    if (r->pos == 6) {
        r->len = (unsigned)(r->buf[0] | r->buf[1] << 8);
        if (r->len + 6 > sizeof r->buf) { r->bad++; r->pos = 0; }
        return false;
    }
    if (r->pos < 6 || r->pos < 4 + 2 + r->len + 4) return false;
    r->pos = 0;
    if (memcmp(r->buf + 2 + r->len, tail, 4)) { r->bad++; return false; }
    return report(r, r->buf + 2, r->len, now);
}

const char *ld2410_state_name(uint8_t state) {
    static const char *const names[] = {"none", "moving", "still", "moving+still"};
    return names[state & 3];
}
