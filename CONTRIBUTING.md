# Contributing

Contributions are welcome: adapters for networks you use, device-type and platform skills, sensor drivers, ports to
other hardware, fixes and field reports.

## Safety first

The safety rules in the core (an unexpected change in a CPU temperature, a temperature sensor or a measuring plug
puts the installation into alarm and turns device control off) rank above every adapter, skill and rule. A
contribution that weakens them, or lets something else override them, will not be merged.

## Original work only

Everything in this repository must be original work, written by you or by your AI assistant, and released under the
licences in [README.md](README.md#licences). Nothing copyrighted by someone else is added, even in part.

Not allowed in the repository:

- Datasheets, application notes, manuals, vendor protocol documents or SDK code, in any form: files, screenshots,
  copied text, copied tables, converted files.
- Code from closed-source apps or firmware, or from other projects.
- Anything that identifies a home or a person: addresses, positions, network names, keys, device identifiers of a
  real installation, recordings.

Allowed:

- Facts: register addresses, frame formats, timings, pin numbers, the codes your own remote sends. Learn the fact,
  then write it down in your own words and in this repository's own structure, and say how you learned it: measured
  on your own device, or read from a named source.
- References: name the source and link to it. Do not copy it.
- Make and model names, only to say which device a driver, skill or result is for.

Open-source dependencies are used under their own licences and are not copied into the repository. Every source file
starts with an SPDX licence identifier.

## Pull request checklist

- [ ] Only original work; sources listed as references.
- [ ] Safety rules untouched, or the change reviewed with them in mind.
- [ ] No personal or home-identifying data.
- [ ] Tested on hardware (say which board and which sensors), or marked as an AI draft.
