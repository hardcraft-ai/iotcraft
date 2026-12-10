// SPDX-License-Identifier: Apache-2.0
// Receiving: the receiver module demodulates the carrier and pulls its output low during a burst. Every edge is time
// stamped in an interrupt; the signal ends after a silence of IR_GAP_US.
// Sending: a PWM slice makes the carrier at a third duty cycle, switched on for a mark and off for a space, the times
// counted from the start so that errors do not add up.
#include "ir.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "craft.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

#define IR_GAP_US 100000        // silence that ends a signal
#define IR_LEARN_MS 20000       // how long learning waits for a press
#define IR_MIN 8                // fewer durations than this is noise

typedef struct {
    uint16_t n;
    uint16_t khz;
    uint16_t d[IR_MAX];
} slot_t;

static slot_t slots[IR_SLOTS];
static unsigned PIN_IR_RX, PIN_IR_TX;

// Receiving
static volatile uint16_t rx_d[IR_MAX];
static volatile unsigned rx_n;
static volatile uint32_t rx_last;
static volatile bool rx_started, rx_overflow;
static bool learning;
static int learn_slot;
static uint32_t learn_until;
static craft_link_t learn_to;

static void rx_edge(void) {
    uint32_t ev = gpio_get_irq_event_mask(PIN_IR_RX);
    if (!ev) return;
    gpio_acknowledge_irq(PIN_IR_RX, ev);
    uint32_t now = time_us_32();
    if (!learning) return;
    if (!rx_started) {
        if (!(ev & GPIO_IRQ_EDGE_FALL)) return;     // a signal starts with a mark
        rx_started = true;
        rx_n = 0;
    } else if (rx_n < IR_MAX) {
        uint32_t d = now - rx_last;
        rx_d[rx_n++] = (uint16_t)(d > 65535 ? 65535 : d);
    } else {
        rx_overflow = true;
    }
    rx_last = now;
}

void ir_init(unsigned rx_pin, unsigned tx_pin) {
    PIN_IR_RX = rx_pin;
    PIN_IR_TX = tx_pin;
    gpio_init(PIN_IR_RX);
    gpio_set_dir(PIN_IR_RX, GPIO_IN);
    gpio_pull_up(PIN_IR_RX);
    gpio_add_raw_irq_handler(PIN_IR_RX, rx_edge);
    gpio_set_irq_enabled(PIN_IR_RX, GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE, true);
    irq_set_enabled(IO_IRQ_BANK0, true);

    gpio_set_function(PIN_IR_TX, GPIO_FUNC_PWM);
    pwm_set_chan_level(pwm_gpio_to_slice_num(PIN_IR_TX), pwm_gpio_to_channel(PIN_IR_TX), 0);
    pwm_set_enabled(pwm_gpio_to_slice_num(PIN_IR_TX), true);
    for (int i = 0; i < IR_SLOTS; i++) slots[i].khz = 38;
}

static void learn_done(const char *text) {
    learning = false;
    craft_send(learn_to, text);
}

void ir_poll(void) {
    if (!learning) return;
    uint32_t now = time_us_32();
    if (rx_started && now - rx_last > IR_GAP_US) {
        uint32_t s = save_and_disable_interrupts();
        unsigned n = rx_n;
        bool over = rx_overflow;
        rx_started = false;
        rx_overflow = false;
        restore_interrupts(s);
        if (n < IR_MIN) return;                     // a stray flash: keep listening
        if (n % 2 == 0) n--;                        // end on a mark
        slot_t *sl = &slots[learn_slot];
        for (unsigned i = 0; i < n; i++) sl->d[i] = rx_d[i];
        sl->n = (uint16_t)n;
        uint32_t total = 0;
        for (unsigned i = 0; i < n; i++) total += sl->d[i];
        char b[96];
        snprintf(b, sizeof b, "ir %d: %u durations, %lu ms%s\n", learn_slot, n, (unsigned long)(total / 1000),
                 over ? ", too long: cut short" : "");
        learn_done(b);
    } else if ((int32_t)(to_ms_since_boot(get_absolute_time()) - learn_until) > 0 && !rx_started) {
        learn_done("ir: nothing received\n");
    }
}

static void send(const slot_t *sl) {
    uint slice = pwm_gpio_to_slice_num(PIN_IR_TX), ch = pwm_gpio_to_channel(PIN_IR_TX);
    uint32_t wrap = 125000u / sl->khz - 1;          // 125 MHz system clock
    pwm_set_clkdiv(slice, 1.0f);
    pwm_set_wrap(slice, (uint16_t)wrap);
    bool was = learning;
    learning = false;                               // not our own light
    absolute_time_t t = get_absolute_time();
    for (unsigned i = 0; i < sl->n; i++) {
        pwm_set_chan_level(slice, ch, i % 2 ? 0 : (uint16_t)((wrap + 1) / 3));
        t = delayed_by_us(t, sl->d[i]);
        busy_wait_until(t);
    }
    pwm_set_chan_level(slice, ch, 0);
    sleep_ms(5);
    rx_started = false;
    learning = was;
}

static int slot_arg(const char **a) {
    char *end;
    long n = strtol(*a, &end, 10);
    if (end == *a || n < 0 || n >= IR_SLOTS) return -1;
    *a = end;
    return (int)n;
}

const char ir_help[] = "++ir learn N  ++ir send N  ++ir show N  ++ir clear N  ++ir add N us us ...  ++ir khz N K  ++ir list"
                       "   (slots 0-7, durations mark space mark ... in us)\n";

bool ir_command(const char *a) {
    char b[160];
    const char *rest, *dummy;
    if (!a) { craft_reply(ir_help); return true; }
    if (craft_is_cmd(a, "list", &rest)) {
        int n = 0;
        for (int i = 0; i < IR_SLOTS; i++)
            if (slots[i].n) n += snprintf(b + n, sizeof b - (size_t)n, "%d:%u ", i, slots[i].n);
        snprintf(b + n, sizeof b - (size_t)n, n ? "\n" : "all empty\n");
        craft_reply(b);
        return true;
    }
    const char *sub = a;
    if (!craft_is_cmd(a, "learn", &rest) && !craft_is_cmd(a, "send", &rest) && !craft_is_cmd(a, "show", &rest) &&
        !craft_is_cmd(a, "clear", &rest) && !craft_is_cmd(a, "add", &rest) && !craft_is_cmd(a, "khz", &rest))
        return false;
    int s = rest ? slot_arg(&rest) : -1;
    if (s < 0) { craft_reply("error: slot 0-7\n"); return true; }
    slot_t *sl = &slots[s];
    if (craft_is_cmd(sub, "learn", &dummy)) {
        if (learning) { craft_reply("error: already learning\n"); return true; }
        learn_slot = s;
        learn_to = craft_link();
        learn_until = to_ms_since_boot(get_absolute_time()) + IR_LEARN_MS;
        rx_started = false;
        learning = true;
        craft_reply("ok: press the remote's button once, pointing at the receiver\n");
    } else if (craft_is_cmd(sub, "send", &dummy)) {
        if (!sl->n) { craft_reply("error: empty slot\n"); return true; }
        send(sl);
        craft_reply("ok\n");
    } else if (craft_is_cmd(sub, "show", &dummy)) {
        // ++ir add lines that rebuild the slot, short enough for any link
        snprintf(b, sizeof b, "++ir clear %d\n++ir khz %d %u\n", s, s, sl->khz);
        craft_reply(b);
        for (unsigned i = 0; i < sl->n;) {
            int n = snprintf(b, sizeof b, "++ir add %d", s);
            while (i < sl->n && n < (int)sizeof b - 8) n += snprintf(b + n, sizeof b - (size_t)n, " %u", sl->d[i++]);
            snprintf(b + n, sizeof b - (size_t)n, "\n");
            craft_reply(b);
        }
        snprintf(b, sizeof b, "ok %u durations\n", sl->n);
        craft_reply(b);
    } else if (craft_is_cmd(sub, "clear", &dummy)) {
        sl->n = 0;
        craft_reply("ok\n");
    } else if (craft_is_cmd(sub, "khz", &dummy)) {
        long k = strtol(rest, NULL, 10);
        if (k >= 20 && k <= 60) sl->khz = (uint16_t)k;
        snprintf(b, sizeof b, "%u\n", sl->khz);
        craft_reply(b);
    } else {                                        // add
        char *end;
        for (;;) {
            long d = strtol(rest, &end, 10);
            if (end == rest) break;
            if (d <= 0 || d > 65535 || sl->n >= IR_MAX) { craft_reply("error: duration 1-65535 us, at most 700 in a slot\n"); return true; }
            sl->d[sl->n++] = (uint16_t)d;
            rest = end;
        }
        snprintf(b, sizeof b, "ok %u durations\n", sl->n);
        craft_reply(b);
    }
    return true;
}
