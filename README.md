# IoTCraft

Open building blocks for a home or field sensor network: nodes, adapters to other networks, a server and a UI. Each
builder puts together the installation they want with their own AI.

Part of [Hardcraft](https://hardcraft.ai): open bench tools for embedded developers, designed with AI.

> **Status:** starting points (December 2026). The plan is in [docs/plan.md](docs/plan.md).

## Devices and builds

A **device** says what a thing does and how it answers: its readings, their JSON, its commands. That face to the
outside is the same however the device is made. A **build** is one way of making it: ready-made modules on jumper
wires to some controller, or a circuit board for some processor. A build has its wiring (or board), its firmware, a
README and AGENTS.md, notes for the AI that works on it.

| Device | What | Builds |
|---|---|---|
| [room-multitool](devices/room-multitool) | temperature, humidity, pressure, light, presence, sound level, infrared remote for one room | [pico-w-jumpers](devices/room-multitool/builds/pico-w-jumpers) |

Wiring of module builds is described as data and drawn with
[Hardcraft wiring](https://github.com/hardcraft-ai/craftcore/tree/main/wiring): one `wiring.toml` gives the
drawing, the connection table, the checks, the firmware's pin header and a KiCad schematic.

## Web sites

Every device with a `site.toml` gets its own site, made from the documents in this repository by
[site/build.py](site/build.py): the device's interface, each build with its wiring and AI notes, the Markdown itself
and an `llms.txt` for the reader's AI. The room multitool's is [swiss.hardcraft.ai](https://swiss.hardcraft.ai).

```sh
python3 site/build.py devices/room-multitool out/
```

## Libraries

[lib](lib): sensor drivers that run on any processor (they see the I2C bus through a two-call interface), and
[lib/pico](lib/pico) for the Raspberry Pi Pico: software I2C on any pins, a serial port on PIO, infrared learn and
send. Nodes are built on [craftcore](https://github.com/hardcraft-ai/craftcore): one line protocol over USB, Wi-Fi
(TCP) and Bluetooth LE, discovery, Wi-Fi settings and firmware update.

## Licences

Code: Apache-2.0 ([LICENSE](LICENSE)). Documentation and drawings: CC BY 4.0 ([docs/LICENSE](docs/LICENSE)). Hardware
design files: CERN-OHL-S-2.0.
