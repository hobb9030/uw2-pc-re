# Project status

**Snapshot date:** 2026-12-18.
**State:** active development, work in progress, not a finished game.

This document describes the public snapshot honestly. If a feature is listed as
"prototype", it means the code path exists and has been exercised in the private
development tree, but it may be incomplete, approximate or not yet verified
byte-for-byte against the original.

## What can already be demonstrated

The following areas exist in the public source and are known to have working
paths in the development tree:

- **Media and format decoders** — LS10/LS11/LW11 archives, text banks, image
  sets, palettes, the game font, portrait (KAO) and character sprites.
- **Opening and menus** — opening scenes, title, start menu, hero selection and
  the new-game confirmation/name-entry flow.
- **New game** — party initialisation, world template and writing the initial
  save slot to a copy of the save container (the original save file is not
  modified).
- **Town screen** — port graphics, the side panel, tab menus, common list
  forms, walkable townspeople and the journal/info forms that have been ported.
- **Save and load** — reading the 10-slot save container, the slot selection
  screen, and writing selected state fields into a save slot while preserving
  the rest of the slot's bytes.
- **Buildings and services** — entry checks, greeting and menu flow; church and
  bank actions; market buy/sell/rate and invest; pub services, including
  recruiting; lodge/port information and gossip/meet/hire flows; shipyard
  repair, sell and part of remodel; harbour supply and moor.
- **Game logic** — the story-script VM, route matching, dialog layer and the
  state machines for the implemented service actions.
- **Platform layer** — SDL3 window, keyboard queue, tick accumulator and
  software-rendered indexed-colour frames.

"Part of remodel" means some sub-flows are still missing. The list above is a
summary, not a guarantee that every branch in every listed service is complete.

## What is not finished

- **A complete game loop.** There is no end-to-end playable campaign yet.
- **The sea phase.** Sailing, navigation, fleet movement, ports of call and the
  world-map journey still need substantial work.
- **Combat and duels**, the ending sequence, and several story actions.
- **Remaining services and sub-menus**, including some shipyard construction,
  shipyard rename, harbour sail, palace, item shop, collector/cartographer and
  guild job assignment flows.
- **Audio.** The OPL2/OPL3 music and sound backend is planned but not integrated
  in this snapshot. CD audio is also not implemented.
- **Full input and UI parity.** The port still exposes many development command
  line switches and does not yet reproduce all original mouse/keyboard
  interactions.
- **Cross-platform cleanup.** The default data paths and some string paths are
  Windows-oriented. Linux is a target, but this snapshot has not been validated
  on Linux. Treat Linux as "builds from portable C11 + SDL3 code, runtime
  support still to be verified".
- **Public test harness.** The private tree runs 54 automated gates and its
  native layer tests; most of them need the original data and local research
  fixtures. They are not included in this first public snapshot yet. Porting
  the harness to a clean, documented form is an explicit roadmap item.
- **Packaging, installers, CI and releases.** Not set up yet.

## Evidence quality

The port uses three evidence markers in comments and docs:

- `[F]` — verified against the original files with a reproducible check.
- `[D]` — implemented from documentation/a behavioural oracle and not yet
  byte-verified against this binary.
- `[G]` — approximation or guess, for example UI geometry or timing.

A large part of the newer gameplay work is `[D]`: the behaviour is based on
documented rules and the behaviour oracle and is exercised by tests, but not
every instruction or pixel has been compared with the original. Treat `[D]` and
`[G]` code as working hypotheses. This is intentional in a work-in-progress
port, but it is not the same as a finished, fully verified product.

At the time of this snapshot the private development tree reported:

- 54 automated verification gates, 0 failing;
- 24 build targets, including the port and data-driven test executables;
- the native layer test suite passing;
- a clean build with warnings enabled and no compiler warnings.

These numbers describe the private tree, not a claim that every path is fully
verified or that the public snapshot is a complete game.

## Known bugs and rough edges

- Mixed `/` and `\` separators in some default paths.
- Many developer options in `main.c`; the command line is not yet a polished
  end-user interface.
- Some menus use functional approximations for layout and timing (`[G]`).
- Some data tables are generated from the original logic and require care when
  regenerated; there is no generation pipeline in this public snapshot.
- The codebase is flat (one `src/` directory) and is not yet split into core,
  game, platform and tool libraries. This makes the current snapshot easy to
  inspect but not yet a clean long-term architecture.

## How to tell whether something works

Until the public harness is available, use this order:

1. Check the corresponding source module and its comment markers.
2. Build the snapshot and run the paths described in [building.md](building.md).
3. Compare visible behaviour with your own legally obtained copy of the
   original. Record the OS, compiler, SDL version and the scenario you ran.
4. If a behaviour disagrees with the original, the original is right. Add the
   evidence to the issue or pull request.

See [research-methodology.md](research-methodology.md) for the rules used when
the private tree was built.
