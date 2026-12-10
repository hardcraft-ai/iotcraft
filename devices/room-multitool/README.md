# Room multitool

A "Swiss army knife" for one room: it measures temperature, humidity, pressure, light, presence and sound level, and
drives a heat pump or another device by infrared. This page is the device: what it does and how it answers. A
**build** is one way of making it (modules on jumper wires to some controller, or a circuit board for some
processor); every build answers the same way, so a server, an app or an AI does not need to know which one it
talks to.

## Builds

| Build | Controller | Made of | State |
|---|---|---|---|
| [pico-w-jumpers](builds/pico-w-jumpers) | Raspberry Pi Pico W | ready-made modules on jumper wires | firmware builds, not yet run on the bench |

A new build is a folder under `builds/` with its `wiring.toml` (or a board), its firmware, a README and AGENTS.md.
It uses the device's [core](core) for everything the outside world sees and the drivers in [../../lib](../../lib).

## Interface

The Hardcraft line protocol of [craftcore](https://github.com/hardcraft-ai/craftcore): the same text lines over USB
serial, TCP on Wi-Fi and Bluetooth LE. craftcore answers its own commands (`++id`, `++ver`, `++wifi`, `++fw`,
`++help`, ...); the device adds these:

| Command | Answer |
|---|---|
| `++read` | one reading, measured now, as one JSON line |
| `++stream S` | a reading every S seconds on this link, until `++stream 0` |
| `++scan` | what the build found, a line per sensor, probed again |
| `++radar` | the presence radar's state and counters, one line |
| `++ir learn N` | wait up to 20 s for one press of a remote and keep it in slot N (0-7) |
| `++ir send N` | send slot N |
| `++ir show N` | slot N as the `++ir add` lines that rebuild it |
| `++ir add N us us ...` | add durations (mark, space, mark, ... in microseconds) to slot N |
| `++ir clear N`, `++ir khz N K`, `++ir list` | empty a slot, set its carrier frequency, list the slots in use |

### A reading

```json
{"up":312,"t":21.84,"rh":38.6,"p":1003.21,"t2":22.40,"lux":143.2,
 "presence":{"state":"still","move_cm":0,"move_e":0,"still_cm":120,"still_e":54},"cpu_t":29.4,"err":0}
```

| Field | Meaning | Unit |
|---|---|---|
| `up` | time since start | s |
| `t`, `rh` | air temperature and relative humidity, from the best sensor the build has | °C, % |
| `p` | air pressure at the sensor (not reduced to sea level) | hPa |
| `t2` | a second temperature, from the other sensor, for comparison | °C |
| `lux` | illuminance | lx |
| `rgbw` | raw red, green, blue, white counts of a colour light sensor | counts |
| `presence` | radar: `state` none / moving / still / moving+still; distances and energies (0-100) of the moving and the still target | cm |
| `pir` | a passive infrared detector sees motion | 0 / 1 |
| `db` | sound level, A-weighted; no sound is stored or sent | dB |
| `cpu_t` | the controller's own temperature, which the safety rules watch | °C |
| `err` | failed sensor reads since start | count |

A field is left out when the build has no such sensor or it did not answer. New fields may be added; existing ones
keep their name, unit and meaning.

### Infrared

A heat pump's remote sends its whole state (mode, temperature, fan, swing) in every press. The device keeps raw
timings: learn one slot per wanted state ("heat 21", "off"), or let a server that knows the pump's format write the
slot with `++ir add`. Slots are in memory; the server keeps them and loads them again after a restart.

## Checking a build

Every build must pass the same check against the interface (to be written: `test/`): the commands above answer in
the formats above, a reading arrives every S seconds after `++stream S`, an infrared slot written with `++ir add`
comes back the same from `++ir show`.

## Placement

The temperature and humidity sensor must not feel the build's own heat: a controller on Wi-Fi and a radar warm the
air around them by a degree or more. The sensor goes below or beside them, in the air that comes in, never above.
Compare with a reference thermometer after an hour of running before trusting `t`.
