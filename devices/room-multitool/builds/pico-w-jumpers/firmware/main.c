// SPDX-License-Identifier: Apache-2.0
// Room multitool on a Pico W with modules on jumper wires (../wiring.svg). The pins come from board_pins.h, made from
// ../wiring.toml. Every I2C sensor has its own pair of pins and its own supply pin: whatever answers on a pair is
// used, and a sensor that stops answering is switched off and on again.
#include <stdio.h>
#include <string.h>

#include "board_pins.h"
#include "craft.h"
#include "hardware/adc.h"
#include "ir.h"
#include "ld2410.h"
#include "pico/stdlib.h"
#include "pio_uart.h"
#include "room.h"
#include "sensors.h"
#include "softi2c.h"

#define RESTART_AFTER 3     // failed reads in a row before a sensor's supply is cycled

typedef enum { NONE, SHT4X, BME280, BMP280, BH1750, VEML6040 } chip_t;
static const char *const chip_name[] = {"nothing", "SHT40", "BME280", "BMP280", "BH1750", "VEML6040"};

typedef struct {
    const char *where;
    softi2c_t pins;
    unsigned pwr;
    iot_i2c_t bus;
    chip_t chip;
    bme280_t bme;
    uint8_t addr;
    unsigned fails, restarts;
} slot_t;

static slot_t slots[] = {
    {.where = "SHT40 socket", .pins = {PIN_SHT_SDA, PIN_SHT_SCL}, .pwr = PIN_SHT_PWR},
    {.where = "BME280 socket", .pins = {PIN_BME_SDA, PIN_BME_SCL}, .pwr = PIN_BME_PWR},
    {.where = "BH1750 socket", .pins = {PIN_BH_SDA, PIN_BH_SCL}, .pwr = PIN_BH_PWR},
};
#define N_SLOTS (sizeof slots / sizeof slots[0])

static ld2410_t radar;
static pio_uart_t radar_uart = {.rx = PIN_RADAR_RX, .tx = PIN_RADAR_TX, .baud = 256000};
static bool radar_ok;

static uint32_t now_ms(void) { return to_ms_since_boot(get_absolute_time()); }

// A GPIO pin as a supply: full drive strength, a few milliamps at 3.3 V
static void supply(unsigned pin, bool on) {
    gpio_init(pin);
    gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_12MA);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, on);
}

static chip_t probe(slot_t *s) {
    softi2c_init(&s->pins, &s->bus);
    if (sht4x_probe(&s->bus)) return SHT4X;
    if (bme280_probe(&s->bus, &s->bme)) return s->bme.id == 0x60 ? BME280 : BMP280;
    if (bh1750_probe(&s->bus, &s->addr)) return BH1750;
    if (veml6040_probe(&s->bus)) return VEML6040;
    return NONE;
}

static void restart(slot_t *s) {
    supply(s->pwr, false);
    gpio_init(s->pins.sda);         // no current into the sensor through its lines while it is off
    gpio_init(s->pins.scl);
    sleep_ms(50);
    supply(s->pwr, true);
    sleep_ms(5);
    s->chip = probe(s);
    s->fails = 0;
    s->restarts++;
}

static void slot_read(slot_t *s, room_readings_t *r) {
    if (s->chip == NONE) return;
    bool ok = false;
    float t, rh, p, lux;
    switch (s->chip) {
    case SHT4X:
        if ((ok = sht4x_read(&s->bus, &t, &rh))) {
            if (r->has_t) { r->t2 = r->t; r->has_t2 = true; }   // the SHT40 is the reference for t and rh
            r->t = t; r->rh = rh; r->has_t = r->has_rh = true;
        }
        break;
    case BME280:
    case BMP280:
        if ((ok = bme280_read(&s->bus, &s->bme, &t, &p, &rh))) {
            r->p = p; r->has_p = true;
            if (r->has_t) { r->t2 = t; r->has_t2 = true; } else { r->t = t; r->has_t = true; }
            if (s->chip == BME280 && !r->has_rh) { r->rh = rh; r->has_rh = true; }
        }
        break;
    case BH1750:
        if ((ok = bh1750_read(&s->bus, s->addr, &lux))) { r->lux = lux; r->has_lux = true; }
        break;
    case VEML6040:
        if ((ok = veml6040_read(&s->bus, r->rgbw, &lux))) { r->lux = lux; r->has_lux = r->has_rgbw = true; }
        break;
    default:
        break;
    }
    if (ok) { s->fails = 0; return; }
    r->errors++;
    if (++s->fails >= RESTART_AFTER) restart(s);
}

static float cpu_temp(void) {
    adc_select_input(4);
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += adc_read();
    return 27.0f - ((float)sum / 16.0f * 3.3f / 4096.0f - 0.706f) / 0.001721f;
}

static void sample(room_readings_t *r) {
    // The SHT40 slot is read last so that its temperature wins
    for (int i = (int)N_SLOTS - 1; i >= 0; i--) slot_read(&slots[i], r);
    if (radar_ok && radar.frames && now_ms() - radar.last_ms < 2000) {
        r->has_presence = true;
        r->presence = ld2410_state_name(radar.state);
        r->move_cm = radar.move_cm; r->move_e = radar.move_energy;
        r->still_cm = radar.still_cm; r->still_e = radar.still_energy;
    }
    r->cpu_t = cpu_temp();
}

static void scan(char *b, size_t size) {
    int n = 0;
    for (unsigned i = 0; i < N_SLOTS; i++) {
        slot_t *s = &slots[i];
        s->chip = probe(s);
        n += snprintf(b + n, size - (size_t)n, "%s (SDA GP%u, SCL GP%u, supply GP%u): %s, restarted %u times\n", s->where,
                      s->pins.sda, s->pins.scl, s->pwr, chip_name[s->chip], s->restarts);
    }
    snprintf(b + n, size - (size_t)n, "radar: %s\n", !radar_ok ? "no serial port" : radar.frames ? "reporting" : "silent");
}

static void radar_line(char *b, size_t size) {
    snprintf(b, size, "%s: %s, moving %u cm (%u), still %u cm (%u), detection %u cm; reports %lu, bad %lu\n",
             radar.frames && now_ms() - radar.last_ms < 2000 ? "reporting" : "silent", ld2410_state_name(radar.state),
             radar.move_cm, radar.move_energy, radar.still_cm, radar.still_energy, radar.detect_cm,
             (unsigned long)radar.frames, (unsigned long)radar.bad);
}

static bool command(const char *line) { return room_command(line); }

static void line(const char *data, size_t len) {
    craft_reply("error: commands start with ++, see ++help\n");
}

int main(void) {
    static const room_build_t build = {
        .sample = sample, .scan = scan, .radar = radar_line, .ir = ir_command, .ir_help = ir_help,
    };
    static const craft_device_t device = {
        .name = "iotcraft", .title = "IoTCraft", .what = "IoTCraft room multitool (pico-w-jumpers)",
        .command = command, .line = line,
        .help = "++read  ++stream [seconds]  ++scan  ++radar\n"
                "++ir learn|send|show|clear N  ++ir add N us ...  ++ir khz N K  ++ir list\n",
    };
    for (unsigned i = 0; i < N_SLOTS; i++) supply(slots[i].pwr, true);
    supply(PIN_IRRX_PWR, true);
    supply(PIN_MIC_PWR, true);
    supply(PIN_MIC_SEL, false);             // left channel
    sleep_ms(5);
    for (unsigned i = 0; i < N_SLOTS; i++) slots[i].chip = probe(&slots[i]);
    adc_init();
    adc_set_temp_sensor_enabled(true);
    radar_ok = pio_uart_init(&radar_uart);
    ir_init(PIN_IR_RX, PIN_IR_TX);
    room_init(&build);
    craft_init(&device);
    for (;;) {
        craft_poll();
        uint8_t c;
        while (radar_ok && pio_uart_get(&radar_uart, &c)) ld2410_byte(&radar, c, now_ms());
        ir_poll();
        room_poll(now_ms());
    }
}
