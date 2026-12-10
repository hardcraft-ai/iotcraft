# Plan

IoTCraft is the home-and-field side of the Hardcraft family: open building blocks, software and hardware, from which
each person builds the system they want together with their own AI. Nothing here is sold, and there is no product to
certify; every builder is a developer of their own installation.

> **Status:** starting points, written down on 9 December 2026. No code yet.

## Rules behind it

- **Blocks, not a system.** Small, separate pieces: nodes, sensor modules, the server, the UI, adapters, bridges. A
  builder takes only what they need; their AI puts the pieces together.
- **Cross-use is the point.** An installation drives many networks that are not its own, side by side with its own
  nodes. Our own nodes are one adapter among the others, not the centre.
- **One device model.** A device is described the same way whatever network it came from: its capabilities (on/off,
  temperature, power, presence, ...), units and limits, with the network it came through kept as metadata.
- **Adapters work both ways.**
  - *In:* other networks' devices brought into the model: Shelly, Tuya, SmartThings, Twinkly, IR-driven heat pumps,
    Zigbee, our own craftcore nodes, and Matter as one of the controllers (matter.js can take the controller role).
  - *Out:* the model shown to other systems: a Matter bridge (Google Home, Apple Home, Alexa, SmartThings at once,
    locally), Home Assistant MQTT discovery, and MQTT/WebSocket for our own UIs and apps.
  - *Through:* a device from one network can be shown in another, e.g. a Tuya light in Google Home.
- **An adapter says how far it can be trusted.** Connected or not, delay, local or cloud. Rules and the AI know what
  still works during an internet or power outage.
- **Safety above everything, for every adapter.** An unexpected change in any MCU's CPU temperature, any
  temperature sensor or any measuring plug puts the installation into alarm and turns off device control, for
  foreign devices as much as our own. No adapter, skill or rule can override this.
- **Free inside, guarded outside.** MQTT is free inside the house; remote sensors go through a separate, restricted
  and secured MQTT; websites and apps talk to the server over WebSocket.
- **Matter is for builders.** Test vendor IDs are enough. Google Home needs the builder's own free developer project
  with the same VID/PID; the setup skill takes them through it. Matter types cover the common things (temperature,
  humidity, presence, light, plug, contact); everything else stays in IoTCraft's own UI.
- **Nodes on craftcore.** Our own nodes are craftcore devices: one line protocol over USB, TCP and Bluetooth LE, a
  name of their own, discovery with `++id`, Wi-Fi settings only over USB or Bluetooth, and firmware update that
  falls back by itself.
- **The UI is rewritten here.** Lightweight, the same look on the web and in the coming mobile app, over WebSocket.

## Skills

Skills follow the open [Agent Skills](https://agentskills.io) format (a folder with a `SKILL.md`), so they work with
whatever AI the builder uses, not only one.

Two axes, so a new combination needs no new skill:

- **Platform skills** (`skills/platform/<name>`): how to reach a network. Connection, discovery, quirks; an adapter
  is made from it. Shelly, Tuya, SmartThings, Matter, Zigbee, craftcore, ...
- **Device-type skills** (`skills/type/<name>`): what may be done with a kind of device and how to read it.
  Capabilities in the model, sensible limits, typical faults, safety rules of its own. Heat pump, relay and plug,
  light, temperature and humidity, presence radar, freezer, oven, ...

A Shelly-driven floor heating is the Shelly platform skill plus the heating type skill.

Above them:

- **Core skill:** the device model, MQTT topics, safety rules and testing. Every other skill leans on it.
- **Setup skill:** how the AI builds an installation for its user: which blocks, how they are joined.

## Sharing skills

- **In git**, beside the core or in anyone's own repository.
- **An index** generated from them (JSON and a page) so an AI finds what exists; skills in other repositories are
  listed by link.
- **Field reports:** which device model and firmware a skill was tested with, how many installations use it. Worth
  more than the skill itself.
- **Trust.** A skill is instructions to an AI, so a careless or hostile one can steer it into harm. Therefore:
  - the core skill and the safety rules rank above every platform and type skill, and none can override them;
  - CI checks each skill: structure, dangerous instructions, tests against a simulated device;
  - the safety limits of device-type skills for dangerous devices (oven, heating, gas) are reviewed by a person;
  - archive copies of releases (Internet Archive) keep the history and origin of skills verifiable.

## Community

Discussion, skills and field reports live in the Hardcraft-wide forum, GitHub Discussions of the
hardcraft-ai organisation: see [community](https://github.com/hardcraft-ai/community). Field reports use its form, and
the skill index counts from them.

## Homer

Homer is the author's own installation and test bench, nothing more. It is one example setup of IoTCraft and binds
nobody to anything. Its present integrations (Shelly, Tuya, SmartThings freezer, Twinkly, heat pumps, the purkki
nodes) are the first adapters to be moved here, and the model for the ones after them. Homer keeps only its own
configuration: rooms, devices, its own experiments.

## Order of work

1. Device model
2. Safety rules
3. Adapters (first: those moved from Homer)
4. Skills on two axes
5. Sharing and trust
