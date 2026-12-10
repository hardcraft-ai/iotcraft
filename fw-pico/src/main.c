// SPDX-License-Identifier: Apache-2.0
// IoTCraft room sensor on a Raspberry Pi Pico W: temperature, humidity, pressure, light, presence and an infrared
// remote behind the Hardcraft line protocol (USB serial, a TCP socket on Wi-Fi and Bluetooth LE; craftcore brings
// those). Every sensor is optional and found at start.
//
//   ++read             one JSON line with every reading
//   ++stream [S]       a JSON line every S seconds on this link (0 stops; at least 1)
//   ++scan             probe the I2C bus again and list what answers
//   ++radar            the presence radar's report and counters
//   ++ir ...           learn and send infrared remote signals, see ++ir
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "craft.h"
#include "ir.h"
#include "pico/stdlib.h"
#include "pins.h"
#include "radar.h"
#include "sensors.h"

#define SAMPLE_MS 2000

static sensors_t s;
static float cpu_t;
static craft_link_t stream_to;
static unsigned stream_s;
static uint32_t next_sample, next_stream;

static void replyf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void replyf(const char *fmt, ...) {
    char b[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    craft_reply(b);
}

static uint32_t now_ms(void) { return to_ms_since_boot(get_absolute_time()); }

static void sample(void) {
    sensors_read(&s);
    cpu_t = sensors_cpu_temp();
}

// Readings as one JSON object; fields of a sensor that is not there are left out
static int json(char *b, size_t size) {
    int n = snprintf(b, size, "{\"up\":%lu", (unsigned long)(now_ms() / 1000));
#define ADD(...) n += snprintf(b + n, size - (size_t)n, __VA_ARGS__)
    if (s.has_t) ADD(",\"t\":%.2f", (double)s.t);
    if (s.has_rh) ADD(",\"rh\":%.1f", (double)s.rh);
    if (s.has_p) ADD(",\"p\":%.2f", (double)s.p);
    if (s.has_t2) ADD(",\"t2\":%.2f", (double)s.t2);
    if (s.has_lux) ADD(",\"lux\":%.1f", (double)s.lux);
    if (s.has_rgbw) ADD(",\"rgbw\":[%u,%u,%u,%u]", s.rgbw[0], s.rgbw[1], s.rgbw[2], s.rgbw[3]);
    const radar_t *r = radar();
    if (r->seen)
        ADD(",\"presence\":{\"state\":\"%s\",\"move_cm\":%u,\"move_e\":%u,\"still_cm\":%u,\"still_e\":%u,\"out\":%d}",
            radar_state_name(r->state), r->move_cm, r->move_energy, r->still_cm, r->still_energy, r->out);
    ADD(",\"pir\":%d,\"cpu_t\":%.1f,\"err\":%u}\n", gpio_get(PIN_PIR), (double)cpu_t, s.errors);
#undef ADD
    return n;
}

static bool command(const char *line) {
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
        sensors_scan(b, sizeof b);
        craft_reply(b);
    } else if (craft_is_cmd(line, "radar", &a)) {
        const radar_t *r = radar();
        replyf("%s: %s, moving %u cm (%u), still %u cm (%u), detection %u cm, out %d; reports %lu, bad %lu\n",
               r->seen ? "seen" : "silent", radar_state_name(r->state), r->move_cm, r->move_energy, r->still_cm,
               r->still_energy, r->detect_cm, r->out, (unsigned long)r->frames, (unsigned long)r->bad);
    } else if (craft_is_cmd(line, "ir", &a)) {
        if (!ir_command(a)) craft_reply(ir_help);
    } else {
        return false;
    }
    return true;
}

static void line(const char *data, size_t len) {
    craft_reply("error: commands start with ++, see ++help\n");
}

int main(void) {
    static const craft_device_t device = {
        .name = "iotcraft", .title = "IoTCraft", .what = "IoTCraft room sensor",
        .command = command, .line = line,
        .help = "++read  ++stream [seconds]  ++scan  ++radar\n"
                "++ir learn|send|show|clear N  ++ir add N us ...  ++ir khz N K  ++ir list\n",
    };
    sensors_init();
    radar_init();
    ir_init();
    gpio_init(PIN_PIR);
    gpio_set_dir(PIN_PIR, GPIO_IN);
    gpio_pull_down(PIN_PIR);
    craft_init(&device);
    for (;;) {
        craft_poll();
        radar_poll();
        ir_poll();
        uint32_t t = now_ms();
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
}
