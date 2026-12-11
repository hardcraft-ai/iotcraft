# Notes for an AI working on this build

Room multitool on a Raspberry Pi Pico W (RP2040), modules on jumper wires. Read [README.md](README.md) and the
device's [README](../../README.md) first: the device README is the interface every build must keep.

## Where things are

| What | File | Made by |
|---|---|---|
| Which pin goes where | `wiring.toml` | hand: the only place a pin is chosen |
| Wiring drawing, table, checks, 3D scene | `wiring.svg`, `wiring.md`, `wiring.scene.json` | `python3 <craftcore>/wiring/wiring.py wiring.toml` |
| Firmware pins | `firmware/board_pins.h` | the same command |
| KiCad schematic | `schematic/` | the same command with `--schematic` (needs pcbcraft) |
| Commands and JSON, shared by every build | `../../core/room.c` | hand |
| Sensor drivers, shared by every device | `../../../../lib/*.c` | hand; no Pico calls in them |
| Pico-only parts: software I2C, PIO serial port, infrared | `../../../../lib/pico/` | hand |
| This build's glue | `firmware/main.c` | hand |

Module descriptions (pin order, supply range, I2C address, whether the order is checked) are in
[ModuleCraft](https://github.com/hardcraft-ai/modulecraft) (`modules/<id>/module.toml`). A module this build needs and that is not there gets a
folder there (`modulecraft new`), not a special case here.

## Decisions, and why

- **Point to point, wasting pins.** Every wire joins one Pico pin to one module pin (decided 10 Dec 2026: the easiest
  wiring even if it costs pins, as long as they last). So: software I2C on its own pin pair per sensor, the small
  sensors fed from GPIO pins, a ground pin per module. Do not "save pins" by sharing a bus unless the pins run out.
- **Ribbons.** A module's pins go to neighbouring Pico pins in the module's order; below the Pico the module is
  turned to face it, so the order runs from the higher pin number down. Keep this when moving anything.
- **The radar's serial port is on PIO** (GP27 out to its RX, GP26 in from its TX), because the pins that keep its wires together are not
  hardware UART pins. Its OUT pin is left open: the serial reports carry the same state.
- **The microphone** has its own supply from GP22 and SEL held low by GP18 (left channel). Its I2S reading is not
  written yet: BCLK GP21, LRCL GP19, DATA GP20; LRCL is not next to BCLK, so the PIO program drives
  LRCL with `set` and BCLK by side-set.
- **The infrared transmitter** runs from VSYS (about 4.7 V), not the 3.3 V regulator; carrier from PWM on GP28.
- **The SHT40 is the reference** for `t` and `rh`; the BME280's temperature goes to `t2`.
- **A sensor that fails three reads in a row** gets its supply pin switched off for 50 ms and is probed again
  (`restarts` in `++scan`).

## Before trusting the hardware

- The GY-BME280's pin order is not checked against a module in hand (versions differ; the order VIN GND SCL SDA is
  known, which end VIN is at is not). The radar's order is TX RX OUT GND VCC from the maker's manual (pin 1 at the
  right seen from the antenna side), the microphone's from the maker's board file. Check each print once, then set
  `verified = "module"` with a dated note in its module file.
- Never flash without naming the port: a bench may have many boards (`sh firmware/flash.sh /dev/cu.usbmodemXXXX`).
- After the first run: `++scan` must list SHT40, BME280 and BH1750 in their sockets; `++radar` must say reporting.

## Open

- Sound level, infrared slots in flash, readings to MQTT, the conformance check of the device interface
  (`../../test/`), self-heating measured against a reference.
- A board instead of jumpers is a new build (`builds/pico-w-board`), started from `schematic/`.
