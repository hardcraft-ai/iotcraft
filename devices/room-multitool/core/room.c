// SPDX-License-Identifier: Apache-2.0
#include "room.h"

#include <stdio.h>
#include <stdlib.h>

#include "craft.h"

#define SAMPLE_MS 2000

static const room_build_t *B;
static room_readings_t r;
static craft_link_t stream_to;
static unsigned stream_s;
static uint32_t next_sample, next_stream, now;

const char room_help[] = "++read  ++stream [seconds]  ++scan  ++radar  ++ir ...\n";

static uint32_t now_ms(void) { return now; }

static void sample(void) {
    unsigned errors = r.errors;
    r = (room_readings_t){0};
    r.errors = errors;
    B->sample(&r);
}

// One JSON object on one line; a field whose sensor the build lacks is left out
static int json(char *b, size_t size) {
    int n = snprintf(b, size, "{\"up\":%lu", (unsigned long)(now_ms() / 1000));
#define ADD(...) n += snprintf(b + n, size - (size_t)n, __VA_ARGS__)
    if (r.has_t) ADD(",\"t\":%.2f", (double)r.t);
    if (r.has_rh) ADD(",\"rh\":%.1f", (double)r.rh);
    if (r.has_p) ADD(",\"p\":%.2f", (double)r.p);
    if (r.has_t2) ADD(",\"t2\":%.2f", (double)r.t2);
    if (r.has_lux) ADD(",\"lux\":%.1f", (double)r.lux);
    if (r.has_rgbw) ADD(",\"rgbw\":[%u,%u,%u,%u]", r.rgbw[0], r.rgbw[1], r.rgbw[2], r.rgbw[3]);
    if (r.has_presence)
        ADD(",\"presence\":{\"state\":\"%s\",\"move_cm\":%u,\"move_e\":%u,\"still_cm\":%u,\"still_e\":%u}",
            r.presence, r.move_cm, r.move_e, r.still_cm, r.still_e);
    if (r.has_pir) ADD(",\"pir\":%d", r.pir);
    if (r.has_db) ADD(",\"db\":%.1f", (double)r.db);
    ADD(",\"cpu_t\":%.1f,\"err\":%u}\n", (double)r.cpu_t, r.errors);
#undef ADD
    return n;
}

bool room_command(const char *line) {
    const char *a;
    char b[400];
    if (craft_is_cmd(line, "read", &a)) {
        sample();
        json(b, sizeof b);
        craft_reply(b);
    } else if (craft_is_cmd(line, "stream", &a)) {
        if (a) {
            stream_s = (unsigned)atoi(a);
            stream_to = stream_s ? craft_link() : NULL;
            next_stream = now_ms();
        }
        craft_reply_int(stream_to ? (int)stream_s : 0);
    } else if (craft_is_cmd(line, "scan", &a)) {
        B->scan(b, sizeof b);
        craft_reply(b);
    } else if (craft_is_cmd(line, "radar", &a)) {
        if (!B->radar) { craft_reply("error: no radar in this build\n"); return true; }
        B->radar(b, sizeof b);
        craft_reply(b);
    } else if (craft_is_cmd(line, "ir", &a)) {
        if (!B->ir) craft_reply("error: no infrared in this build\n");
        else if (!B->ir(a)) craft_reply(B->ir_help);
    } else {
        return false;
    }
    return true;
}

void room_init(const room_build_t *build) {
    B = build;
}

void room_poll(uint32_t ms) {
    uint32_t t = now = ms;
    if ((int32_t)(t - next_sample) >= 0) {
        sample();
        next_sample = t + SAMPLE_MS;
    }
    if (stream_to && (int32_t)(t - next_stream) >= 0) {
        char b[400];
        json(b, sizeof b);
        craft_send(stream_to, b);
        next_stream = t + 1000 * (stream_s ? stream_s : 1);
    }
}
