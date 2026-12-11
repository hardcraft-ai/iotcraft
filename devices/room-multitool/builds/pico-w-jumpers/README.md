# Room multitool · Pico W on jumper wires

The [room multitool](../..) made of ready-made modules wired to a Raspberry Pi Pico W with female-to-female jumpers.
Nothing to solder except the infrared transmitter's two LEDs and transistor.

![Wiring](wiring.svg)

- **Wiring:** [wiring.svg](wiring.svg) (the drawing above), [wiring.md](wiring.md) (the same as a table, with the
  checks) and [wiring.scene.json](wiring.scene.json) (the same in 3D, for the viewer), all made from [wiring.toml](wiring.toml) with
  [Hardcraft wiring](https://github.com/hardcraft-ai/craftcore/tree/main/wiring).
- **Schematic:** [schematic/](schematic) (KiCad, made with pcbcraft from the same file; `make.sh` repeats it), drawn
  in [room-multitool-pico-w.svg](schematic/room-multitool-pico-w.svg).
- **Firmware:** [firmware/](firmware). The pins come from `firmware/board_pins.h`, which is made from wiring.toml
  too: change a pin there, never in the code.
- **Notes for an AI working on this build:** [AGENTS.md](AGENTS.md).

## The rule of this build: the easiest wiring

Every wire goes from one Pico pin to one module pin. No breadboard, no splices, no shared bus:

- each I2C sensor has its own two pins (the firmware runs I2C in software on any pins);
- each module has its own ground pin (the Pico has eight);
- the small sensors take their supply from a GPIO pin (they draw well under a milliamp), and the firmware can switch
  a sensor that stops answering off and on again;
- a module's pins land on neighbouring Pico pins in the module's own order, so its wires run side by side like a
  ribbon.

It uses 19 of the Pico's 26 GPIO pins.

## Parts

| Part | What | Where to get it |
|---|---|---|
| Raspberry Pi Pico W (with headers) | controller | any reseller |
| Grove SHT40 (Seeed 101021032) + Grove to female jumper cable | temperature, humidity | Seeed resellers |
| GY-BME280, 4-pin | pressure | unbranded, many sellers |
| Adafruit BH1750 (4681) + STEMMA QT to female jumper cable | light | Adafruit resellers |
| HLK-LD2410C | presence radar | Hi-Link resellers |
| TSOP38238 | infrared receiver | electronics distributors |
| 2 × 940 nm IR LED, 2N7002, 22 Ω, 100 Ω, 10 kΩ, a scrap of prototyping board | infrared transmitter | electronics distributors |
| Adafruit ICS-43434 (6049) | microphone (sound level, coming) | Adafruit resellers |

## Build and flash

```sh
cd firmware
cmake -S . -B build -G Ninja -DPICO_SDK_PATH=/path/to/pico-sdk
ninja -C build
sh flash.sh /dev/cu.usbmodemXXXX            # the Pico's port; or hold BOOTSEL and copy build/room-multitool-full.uf2
```

Then over USB: `++wifi SSID PASSWORD` once, `++scan` to see what was found, `++read` for a reading.

## State

Firmware 0.2.0 builds; not yet run on the bench. The GY-BME280's pin order is not yet checked against one in hand
(dashed in the drawing). Sound level and the conformance check are still to come.
