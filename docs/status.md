# Project status

**Snapshot date:** 2026-12-22.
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
  the new-game confirmation/name-entry flow; the Load Game slot list launches
  the city stored in the selected slot.
- **New game** — party initialisation, world template and writing the initial
  save slot to a copy of the save container (the original save file is not
  modified).
- **Town screen** — port graphics, the side panel, tab menus, common list
  forms, walkable townspeople and the journal/info forms that have been ported.
- **Save and load** — reading the 10-slot save container, the slot selection
  screen, and writing selected state fields into a save slot while preserving
  the rest of the slot's bytes; selecting a slot in Load Game enters its city.
- **Buildings and services** — entry checks, greeting and menu flow; church and
  bank actions; market buy/sell/rate and invest; pub services, including
  recruiting and gambling (Black Jack, poker dice); lodge/port information and
  gossip/meet/hire flows; shipyard repair, sell and part of remodel; harbour
  supply and moor; item shop buy/sell; palace Gold and Defect (other palace
  commands are still incomplete).
- **Game logic and scripts** — the story-script VM, route matching, dialog layer
  and the state machines for the implemented service actions. A headless story
  host core (hero/shared SNR pairs, separate VM contexts, route dispatch,
  slot-persisted story state, `F0`/`F1`, UI/compute/system-value hooks) and
  headless story UI primitives (panels, paged text, waits, yes/no, `C9` menus)
  are present in the source and tested in the private tree, but they are not
  yet wired into the main game loop.
- **Sea and navigation** — a first vertical slice: leaving port, wind and
  current, movement and speed, day/supply/health accounting, weather, watch and
  port discovery, Port Call, arrival and returning to town, plus basic NPC fleet
  movement. Long-term routing and strategic fleet orders are not ported yet.
- **Gambling and duels** — pub gambling (Black Jack and poker dice), a shared
  duel core (balance, damage, AI, experience and save data), duel art/frame
  decoding, an opt-in pub duel screen, and the story-duel `E8` bridge.
- **Naval battle** — a prototype slice: battle core (coast map, turns, fire,
  boarding and duel calls), save/world-fleet adapter, NPC AI, settlement
  (experience, losses, capture, prizes/cargo and surrender), turn flow,
  pre-battle dialog, supporting fleets, outcome screen, loyalty-based
  withdrawal, post-battle consequences and prizes/cargo handling.
- **Platform layer** — SDL3 window, keyboard queue, tick accumulator and
  software-rendered indexed-colour frames.

The lists above are summaries, not a guarantee that every branch in every
listed service or subsystem is complete.

## What is not finished

- **A complete game loop.** There is no end-to-end playable campaign yet, and
  the story host is not connected to the building, city, sea or battle entry
  points.
- **Story content.** Most common quests, royal missions and invitations,
  character storylines, prologues and endings are not ported; story action
  coverage and route integration are incomplete.
- **Sea and world simulation.** The vertical slice is limited: full world-map
  navigation, the route graph and strategic fleet orders, sea events and
  long-term world simulation remain.
- **Combat and duel parity.** The duel and naval-battle prototypes still lack
  complete presentation/timing parity and some scripted paths, including full
  `E8` story integration.
- **Remaining services and sub-menus**, including some shipyard construction,
  shipyard rename, remaining remodel branches, harbour sail/exchange, palace
  meet-ruler/permit/ship/secret-call commands, collector/cartographer and guild
  job assignment flows, and some pub/lodge submenus.
- **Audio.** The OPL2/OPL3 music and sound backend is planned but not integrated
  in this snapshot. CD audio is also not implemented.
- **Full input and UI parity.** The port still exposes many development command
  line switches and does not yet reproduce all original mouse/keyboard
  interactions.
- **Cross-platform cleanup.** The default data paths and some string paths are
  Windows-oriented. Linux is a target, but this snapshot has not been validated
  on Linux. Treat Linux as "builds from portable C11 + SDL3 code, runtime
  support still to be verified".
- **Public test harness.** The private tree runs 67 automated gates and its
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

- 67 automated verification gates, 0 failing;
- 36 build targets, including the port and data-driven test executables;
- the native layer test suite passing;
- a clean build with warnings enabled and no compiler warnings;
- a routine-level oracle self-test matching 60/60 RNG, 4/4 Palace Gold and 6/6
  Palace Defect cases.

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
