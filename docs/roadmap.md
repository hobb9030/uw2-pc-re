# Roadmap

The roadmap is deliberately behaviour-first. Dates are not promised. Items are
ordered by their value to a complete, verifiable port.

## Milestone overview

| Milestone | Content | Current state |
|---|---|---|
| **P0. Skeleton** | Window, input, files, logging, asset replacement, load archives/text. | Mostly in place; still coupled to Windows-style default paths. |
| **P1. Frame** | GRPDRV-equivalent drawing: palette, sprites, tiles, font, fades. | Broad coverage; a few visual paths are `[G]` approximations. |
| **P2. Loop** | Ticks, RNG, calendar/time, world map, navigation. | Calendar/time partially done; sea and navigation are mostly open. |
| **P3. Game systems** | Ports/buildings, trade, ships, crew, dialogs/VM, battles, duels. | Many town services and the dialog/VM layer are prototyped; sea, battles, duels and some services remain. |
| **P4. Audio** | OPL2/OPL3 synthesis, music/effects, optional CD audio. | Not integrated. |
| **P5. Compatibility and packaging** | Save read/write, settings, Windows/Linux builds, releases. | Save read/write is heavily prototyped; packaging, Linux validation and CI are open. |

The acceptance criterion for a "working port" remains a complete story line for
one hero with no lost progress and no duplicated rewards, cross-checked against
the original. That criterion has not been met yet.

## Immediate priorities

1. **Public test harness and fixtures**
   - Move the data-driven C tests and Python gates into the repository.
   - Make game data an external requirement rather than a hard-coded path.
   - Provide a documented smoke test that a new contributor can run.

2. **Finish the service flows already started**
   - Shipyard: new/used ships, remaining remodel branches, rename;
   - harbour: sail and remaining exchange branches;
   - palace, item shop, collector/cartographer, guild job assignment;
   - complete the pub/lodge submenus marked as partially implemented.

3. **Sea phase**
   - Implement the "at sea" screen, navigation, time passage, arrival and the
     transitions between port and sea.
   - Then connect fleet movement and the world map to the story VM.

4. **Combat, duels and endings**
   - Port the remaining battle/duel state machines and the ending sequence.
   - Verify with the original using deterministic input scripts.

5. **Audio**
   - Integrate the chosen OPL3 emulation and the original music data;
   - port the OPL2 driver command stream and the MML playback layer;
   - evaluate optional CD audio support without requiring it.

6. **Cross-platform and packaging**
   - Abstract all path handling and default data locations.
   - Validate Linux builds and runtime paths.
   - Add CI for at least Windows and Linux builds.
   - Produce clear release archives that contain no game data.

7. **Code quality**
   - Split the flat source tree into clear layers.
   - Move the developer CLI out of the application entry point.
   - Reduce compile-time coupling and document the data structures.
   - Remove remaining TODO placeholders and mark each missing branch.

## Public-facing work

- Publish the research notebook as carefully translated, topic-based English
  notes. Some of that is already in [../research/](../research).
- Add a GitHub issue template asking for: OS, compiler, SDL3 version, whether
  the reporter has a legally obtained copy, exact steps and expected/actual
  behaviour.
- Add a contribution guide for data-free pull requests (already started in
  [collaboration.md](collaboration.md)).
- Add a stable list of "good first issues": small, self-contained code or
  documentation tasks that do not require the original game to start.

## How progress is recorded

- Cross-checks and behavioural findings are recorded in the research notes.
- Source comments carry `[F]`, `[D]` or `[G]` markers.
- A feature is considered more trustworthy when it has a reproducible check
  against the original files, not when it merely "looks right" in a frame.
- When a documented rule conflicts with the original, the discrepancy is
  recorded and the original wins.

See [status.md](status.md) for the current state and
[ai-collaboration.md](ai-collaboration.md) for ways that AI-assisted
contributors can attack the open research tasks.
