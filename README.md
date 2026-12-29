# UW2 PC Portable

A work-in-progress native port of **Uncharted Waters: New Horizons** (大航海時代II,
*Daikoukai Jidai II*), the 1994 MS-DOS game by KOEI, to modern systems such as
Windows and Linux.

> **Status: work in progress. This is not a finished game and not a playable
> full-game replacement yet.** The repository is a public development snapshot:
> parts of the UI, save system and town services, plus prototype sea/duel/
> naval-battle and story-host code, are present, while the full story content
> and playable campaign are still missing. See [docs/status.md](docs/status.md)
> for the current coverage and known gaps.

The port is written in C11 and uses SDL3 for the window, input and display
layer. It does not ship game data. To run it, you need a legally obtained copy
of the original English MS-DOS release.

**If you want to help or contribute with the project, contact me by email at hobb90922@gmail.com**

## Project goals

- Reimplement the game's behaviour as portable source code, keeping the
  original 16-bit arithmetic, timing and data semantics where they matter.
- Run on modern desktop systems. Windows is the current development platform;
  Linux is the next target and has not been validated for this snapshot yet.
- Keep the original game files as the single source of truth. The port reads
  them at runtime; no assets are bundled or redistributed.
- Leave a useful research trail so other developers and AI-assisted
  contributors can continue the work. See [docs/collaboration.md](docs/collaboration.md)
  and [docs/ai-collaboration.md](docs/ai-collaboration.md).

This is an independent, non-commercial preservation and interoperability
project. It is not affiliated with, sponsored by or endorsed by Koei Tecmo
Games Co., Ltd.

## Legal notice in brief

**Uncharted Waters: New Horizons** and **Daikoukai Jidai II** were developed and
published by KOEI (today Koei Tecmo Games Co., Ltd.). All rights in the game,
including its code, graphics, music, text, names and trademarks, belong to Koei
Tecmo Games Co., Ltd. and its affiliates. This repository does **not** contain
the original game executables, data archives, graphics, sound, music, text banks
or save files. You must supply your own legally acquired copy of the game.

The project's own code and documentation are released under the MIT License
(see [LICENSE](LICENSE)). That license does not cover the game or any
third-party material. Read [LEGAL.md](LEGAL.md) before using or contributing.

## What is in this repository

| Path | Contents |
|---|---|
| [`src/`](src) | C11 port sources. All code comments are in English. |
| [`docs/`](docs) | English documentation: status, architecture, build, research sources, roadmap and collaboration guides. |
| [`research/`](research) | Public research notes on the target release, binary layout, data formats and script VM. |
| [`src_dos/`](src_dos) | C-source recovery workspace: recovered C, reconstructed stage-1 assembly, recovery tools and methodology. |
| [`CMakeLists.txt`](CMakeLists.txt) | Portable CMake build for Windows and Linux. |
| [`LICENSE`](LICENSE) | MIT license for the project's own work. |
| [`LEGAL.md`](LEGAL.md) | Copyright, asset policy and takedown information. |
| [`CREDITS.md`](CREDITS.md) | Game rights holders, prior research and tools. |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | How to contribute safely and usefully. |

## C-source recovery workspace

The [`src_dos/`](src_dos) directory is a separate, self-contained workspace for
recovering the original C sources of `MAIN.EXE` from the project's byte-exact
stage-1 assembly. It contains the recovered C files and their manifest, the
reconstructed stage-1 assembly, the recovery tools and the methodology. The
task is distinct from the portable port: original C stays C, original ASM
helpers stay ASM. The workspace needs a locally supplied `MAIN.EXE`, Microsoft
C 6.00A and DOSBox; it does not distribute them. Start with
[`src_dos/README.md`](src_dos/README.md).

## Quick start

Requirements:

- CMake 3.21 or newer and a C11 compiler (GCC, Clang or MSVC).
- SDL3 development files, version 3.2 or newer. Point CMake at them with
  `CMAKE_PREFIX_PATH` or `SDL3_DIR` if SDL3 is not installed system-wide.
- A legally obtained copy of the original English MS-DOS release of
  Uncharted Waters: New Horizons.

```sh
# From the repository root. Put the original files in uw2_orig/ first.
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/SDL3
cmake --build build --config Release

# Windows (MinGW single-config build):
./build/bin/uw2_port.exe

# Linux (once the SDL3 build is available):
./build/bin/uw2_port
```

The default data directory is `uw2_orig/`, relative to the working directory.
Place the complete installed game there, including `MAIN.EXE`, `DATA1.LZW`,
`GRAPH.DAT`, `KAO.LZW`, the `SNR*` files and the other original data files.
See [docs/building.md](docs/building.md) for details, options and known
portability limitations. The current snapshot still contains Windows-oriented
default paths; until those are abstracted, run it from the repository root
with an `uw2_orig/` folder.

The no-argument entry point follows the original startup sequence where the
corresponding parts are implemented: intro scenes, title, start menu, hero
selection, a new-game flow, then the town screen and its connected prototypes.
Many in-game actions, the full sea/navigation phase and the story content are
still incomplete.

## Status at a glance

Already prototyped in this snapshot:

- archive, image, text-bank, palette, font and portrait decoders;
- the opening sequence, title, start menu and hero selection;
- new-game party initialisation and saving the initial slot to a copy;
- town screen, panel, tab menus, common list forms and townspeople;
- load/save slot UI and byte-preserving save-slot writes;
- building entry and interaction flows, including the church, bank, market,
  pub, shipyard, harbour, lodge, item shop and palace actions (with incomplete
  branches);
- a sea vertical slice (leaving port, sailing, port call/arrival) and basic NPC
  fleet activity;
- pub gambling (Black Jack and poker dice), the shared duel core/art and the
  pub duel screen;
- a naval-battle prototype: battle core, AI, settlement, turn flow, pre-battle
  dialog, supporting fleets, outcome screen, prizes/cargo and loyalty-based
  withdrawal;
- the story-script virtual machine, the dialog layer, and headless story host
  core/UI primitives (not yet wired into the game loop).

Still missing or incomplete:

- a complete playable game loop, full story integration and the remaining
  storylines, quests, royal missions, prologues and endings;
- full world-map navigation, strategic fleet routing and sea events;
- complete naval-combat/duel presentation parity and several shipyard, harbour,
  palace, collector/cartographer and guild sub-flows;
- audio playback (OPL2/OPL3 and CD audio);
- complete mouse/keyboard/UI parity with the original;
- verified Linux support, packaging and CI;
- a public test harness; the internal work tree has extensive data-driven
  checks, but they depend on local game data and are being prepared for
  publication.

See [docs/status.md](docs/status.md) for the fuller picture and
[docs/roadmap.md](docs/roadmap.md) for what comes next.

## Documentation

| Document | Description |
|---|---|
| [docs/project-overview.md](docs/project-overview.md) | Scope, goals and non-goals. |
| [docs/status.md](docs/status.md) | Work-in-progress status and known gaps. |
| [docs/architecture.md](docs/architecture.md) | Port structure and source-module map. |
| [docs/building.md](docs/building.md) | Build and run instructions, SDL3 setup, limitations. |
| [docs/sources.md](docs/sources.md) | Documentation and prior research used during disassembly and porting. |
| [docs/research-methodology.md](docs/research-methodology.md) | Byte-exact reconstruction, doc-first porting and evidence markers. |
| [docs/roadmap.md](docs/roadmap.md) | Milestones and open work. |
| [docs/collaboration.md](docs/collaboration.md) | How to help and what data is needed. |
| [docs/ai-collaboration.md](docs/ai-collaboration.md) | Guidance for contributors using frontier AI models/agents. |
| [docs/glossary.md](docs/glossary.md) | Terms used in the code and research notes. |
| [research/](research) | Technical research notes (target release, binary map, formats, VM, saves). |
| [`src_dos/README.md`](src_dos/README.md) | C-source recovery workspace, setup and contributor guide. |

## Research background

The port is not a clean-room rewrite from scratch. It builds on a long internal
investigation of the original DOS release, public research by other
reverse-engineering projects, and a byte-exact reconstruction of the original
`MAIN.EXE` used as a behavioural oracle. The public entry points to that work
are listed in [docs/sources.md](docs/sources.md), and the technical highlights
are summarised in [docs/research-methodology.md](docs/research-methodology.md)
and the [research/](research) directory.

The source comments use short evidence markers: `[F]` for facts verified against
the original files, `[D]` for behaviour implemented from documentation and not
yet byte-verified, and `[G]` for guesses or approximations. These markers are
explained in [docs/research-methodology.md](docs/research-methodology.md).

## License and contributing

Project code and documentation: MIT, see [LICENSE](LICENSE).
Game content: © KOEI / Koei Tecmo Games. Not covered by this project's license.

Before opening a pull request, read [CONTRIBUTING.md](CONTRIBUTING.md) and
[LEGAL.md](LEGAL.md). Never commit game files, extracted assets or save files.
