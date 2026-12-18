# Open questions and research opportunities

This is a working list, not a commitment. Some items are "unknown"; others are
"known but not implemented". Both are useful for contributors.

## Gameplay and systems

- **Sea phase and navigation.** Complete the "at sea" state: sailing,
  navigation, fleet movement, arrival, time passing and the transition back to
  port. This is one of the biggest gaps.
- **Naval combat and duels.** State machines, stats, RNG ordering, presentation
  and rewards.
- **Endings and story actions.** Several story-VM actions and the ending flow
  remain unimplemented.
- **Remaining town services.** Palace, item shop, collector/cartographer, guild
  job assignment and the unfinished branches of shipyard/harbour/pub/lodge.
- **Shipyard rename** and remaining construction/remodel sub-flows.
- **Monthly economy and payroll** — implemented in part; verify against the
  original, especially the influence of investments, permits and loyalty.

## Data and formats

- **Event data** (`EVENT0`…`EVENT6.DAT`) and the remaining tables
  (`COLONY.DAT`, `MONSTER.DAT`, `CHIP_NO.DAT`, `WINDCUR.DAT`, `TRANSIT.DAT`).
- **Music format and driver.** The OPL2 driver command stream and `D2.MML` are
  not yet integrated into the port.
- **Ending/loading graphics** (`HDAT.PUT`, `ENDGRP.DAT`, `END_PUT.DAT`).
- **Typing the save-file remaining fields.** Crew, ships, items and many
  unknown bytes are currently preserved but not understood. A complete schema
  would let the port implement more actions and better tests.
- **Portrait and sprite records.** The basic format is known; individual record
  semantics and all rendering rules still need careful documentation.

## VM and script behaviour

- Resolve the remaining ambiguity in how the final route destination offset is
  applied; the current port follows the verified address practice, while one
  instruction-level detail is still marked uncertain in the notes.
- Complete the action-handler semantics for the less common opcodes.
- Verify the two VM contexts' variable/flag lifetimes across new-game and
  save/load transitions.
- Confirm that all script actions preserve the original RNG call order.

## Platform and quality

- Replace Windows-oriented path defaults and mixed path separators.
- Validate Linux builds and runtime data loading.
- Add a public, data-free test harness; make fixtures optional and supplied by
  the user at run time.
- Add CI for Windows (MinGW/MSVC) and Linux.
- Decide how to support optional CD audio without making it a requirement.
- Reduce the developer CLI surface in `main.c` and split the application shell
  from test-only commands.

## Research questions that can be answered without the game binary

Some useful work can be done with the public notes alone:

- write tests for the pure algorithms (VM encoding/decoding, text formatting,
  resource decoders using synthetic containers);
- improve error handling and memory-safety checks;
- build documented synthetic fixtures from the format descriptions;
- port developer tooling to CMake/CTest and add cross-platform CI;
- translate and organise the public research notes.

## What makes a good answer

A good research answer here includes:

1. the question, stated so someone else can reproduce it;
2. the reference files and offsets used (without attaching the files);
3. the exact experiment or command;
4. the observation and its limits;
5. a proposed code/docs change and the correct evidence marker.

See [../docs/ai-collaboration.md](../docs/ai-collaboration.md) for prompt
shapes and [../docs/collaboration.md](../docs/collaboration.md) for the
contribution process.
