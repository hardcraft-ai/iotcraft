# Room sensor

A "Swiss army knife" for one room: temperature, humidity, pressure, light, presence, sound level and an infrared
remote that drives a heat pump. One Raspberry Pi Pico W, always powered over USB, on Wi-Fi. Every sensor is optional:
the firmware finds what is connected, so a builder fits only the parts they want.

> **Status:** first firmware (0.1.0, December 2026), built from ready-made modules on wires. A carrier board follows
> once the firmware works on the bench. Sound level is planned, not written yet.

## Parts

| Function | Part | Connection | Notes |
|---|---|---|---|
| Controller | Raspberry Pi Pico W (RP2040 + CYW43439) | | USB 5 V supply, Wi-Fi and Bluetooth LE |
| Temperature, humidity | SHT40 module (Qwiic / Grove) | I2C 0x44 | the reference for both readings |
| Pressure | BME280 or BMP280 module | I2C 0x76 or 0x77 | a BME280 also gives humidity when there is no SHT40 |
| Light | VEML6040 (colour) or BH1750 | I2C 0x10 / 0x23 | lux, and raw red, green, blue, white on the VEML6040 |
| Presence | 24 GHz radar of the LD2410 family | UART 256000 bit/s + output pin | sees a person sitting still, unlike a PIR |
| Motion (optional) | PIR module with a logic output | GPIO | |
| Infrared receiver | 38 kHz demodulating receiver module | GPIO | for learning a remote's signals |
| Infrared transmitter | two 940 nm IR LEDs, an N-MOSFET or NPN driver | PWM | |
| Sound level (planned) | I2S MEMS microphone module | I2S | level in dB only; no sound is stored or sent |

## Wiring

| Signal | Pico W | Pico pin | Other end |
|---|---|---|---|
| I2C SDA | GP4 | 6 | Qwiic blue / Grove white |
| I2C SCL | GP5 | 7 | Qwiic yellow / Grove yellow |
| Radar TX → Pico | GP9 (UART1 RX) | 12 | radar TX |
| Pico → radar RX | GP8 (UART1 TX) | 11 | radar RX |
| Radar output | GP10 | 14 | radar OUT |
| IR LED driver | GP16 (PWM) | 21 | gate or base of the driver |
| IR receiver | GP17 | 22 | receiver output |
| PIR | GP18 | 24 | PIR output |
| 3.3 V | 3V3 OUT | 36 | I2C modules, IR receiver |
| 5 V | VBUS | 40 | radar, IR LEDs |
| Ground | GND | 3, 8, 13, 18, 23, 28, 33, 38 | everything |

IR transmitter: VBUS → resistor → two IR LEDs in series → driver drain (collector) → ground. With LEDs of about 1.35 V
each and a 22 ohm resistor the pulse current is about 100 mA; the carrier's third duty cycle keeps the average low.

## Placement

The temperature and humidity sensor must not feel the board's own heat. The Pico W on Wi-Fi and the radar warm their
surroundings by a degree or more. Put the SHT40 on its cable below the rest, in the air flow that enters the box,
never above the Pico. Compare with a reference thermometer after an hour of running before trusting the reading.

## Commands

The line protocol is craftcore's: the same lines over USB serial, TCP on Wi-Fi and Bluetooth LE. Besides craftcore's
own (`++id`, `++ver`, `++wifi`, `++fw`, `++help` ...):

| Command | Answer |
|---|---|
| `++read` | one JSON line with every reading |
| `++stream S` | a JSON line every S seconds on this link; `++stream 0` stops |
| `++scan` | probe the I2C bus again and list what answers |
| `++radar` | the radar's last report and counters |
| `++ir learn N` | wait up to 20 s for a remote's press and store it in slot N (0-7) |
| `++ir send N` | send slot N |
| `++ir show N` | slot N as `++ir add` lines that rebuild it |
| `++ir add N us us ...` | append durations (mark, space, mark, ...) to slot N |
| `++ir clear N`, `++ir khz N K`, `++ir list` | empty a slot, set its carrier, list slots in use |

A reading:

```json
{"up":312,"t":21.84,"rh":38.6,"p":1003.21,"t2":22.40,"lux":143.2,"rgbw":[310,569,240,1210],
 "presence":{"state":"still","move_cm":0,"move_e":0,"still_cm":120,"still_e":54,"out":1},"pir":0,"cpu_t":29.4,"err":0}
```

Units: °C, % relative humidity, hPa, lux, centimetres; `up` in seconds; `t2` is the pressure sensor's own temperature
when the SHT40 gives `t`; `cpu_t` is the RP2040's own temperature, which the safety rules watch; `err` counts failed
sensor reads since start.

## Infrared and heat pumps

A heat pump's remote sends the whole state (mode, temperature, fan, swing) in every press, not "up" or "down". The
sensor therefore stores raw timings: learn one slot per state that is wanted ("heat 21", "off"), or let a server that
knows the format of the pump write the slot with `++ir add`. Slots are in RAM for now; the server keeps them and loads
them after a restart.

## Build

```sh
cd fw-pico
cmake -S . -B build -G Ninja -DPICO_SDK_PATH=/path/to/pico-sdk   # -DCRAFTCORE_PATH=... for a local craftcore
ninja -C build
sh flash.sh /dev/cu.usbmodemXXXX     # name the port: the default takes the first one found
```

`build/iotcraft-room-full.uf2` is the first installation (update bootloader and application), `build/iotcraft-room.fw`
an update over craftcore's `++fw`.

## Next

- Sound level from an I2S microphone (PIO), A-weighted dB.
- Readings to MQTT in the device model (docs/plan.md), and a Matter bridge on the server side.
- Infrared slots kept in flash.
- The carrier board: the Pico, sockets for the modules, the IR driver, the sensor tail.
