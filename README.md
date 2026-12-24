# IoTCraft

Open building blocks for a home or field sensor network: nodes, adapters to other networks, a server and a UI. Each
builder puts together the installation they want with their own AI.

[IoTCraft](https://hardcraft.ai/iotcraft/) is part of [Hardcraft](https://hardcraft.ai): open bench tools for embedded developers, designed with AI.

> **Status:** starting points (December 2026). The plan is in [docs/plan.md](docs/plan.md).

## Blocks

| Block | Where | State |
|---|---|---|
| Room sensor: a Raspberry Pi Pico W node with temperature, humidity, pressure, light, presence, sound level and an infrared remote for heat pumps | [docs/room-sensor.md](docs/room-sensor.md) | first firmware in progress |

Nodes are built on [craftcore](https://github.com/hardcraft-ai/craftcore): one line protocol over USB, Wi-Fi (TCP) and
Bluetooth LE, discovery, Wi-Fi settings and firmware update.

## Licences

Code: Apache-2.0 ([LICENSE](LICENSE)). Documentation and drawings: CC BY 4.0 ([docs/LICENSE](docs/LICENSE)). Hardware
design files, when there are some: CERN-OHL-S-2.0.
